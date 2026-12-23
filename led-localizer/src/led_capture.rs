use std::cmp::{max, min};
use std::io::Write;
use std::time::Duration;
use std::thread;

use image::{ImageBuffer, Rgb};
use nokhwa::pixel_format::RgbFormat;
use nokhwa::utils::{CameraFormat, CameraIndex, FrameFormat, RequestedFormat, RequestedFormatType, Resolution};
use nokhwa::Camera;

use crate::{CAMERA_INDEX, N_LEDS};

const BRIGHTNESS_THRESHOLD: u16 = 240;

pub struct CaptureController {
    camera: Option<Camera>,
    save_debug_pictures: bool,
    pub captures: Vec<LEDCapture>,
}

pub struct LEDCapture {
    pub theta: f32,
    pub radius: f32,
    pub height: f32,
    pub resolution_x: u32,
    pub resolution_y: u32,
    pub led_positions: Vec<Option<ScreenCoord>>,
}

pub struct ScreenCoord {
    pub x: u32,
    pub y: u32,
}

impl CaptureController {
    pub fn new(save_debug_pictures: bool) -> CaptureController {
        CaptureController {
            camera: Some(Self::init_camera()),
            save_debug_pictures,
            captures: Vec::new(),
        }
    }

    pub fn new_from_file(path: &str) -> CaptureController {
        let mut controller = CaptureController {
            camera: None,
            save_debug_pictures: false,
            captures: Vec::new(),
        };
        
        controller.read_captures(path);
        controller
    }

    pub fn read_captures(&mut self, path: &str) {
        let contents = std::fs::read_to_string(path).unwrap();
        let lines: Vec<&str> = contents.lines().collect();
    
        let mut i = 0;
    
        while i < lines.len() {
            let theta = lines[i].parse::<f32>().unwrap().to_radians();
            i += 1;

            let radius = lines[i].parse::<f32>().unwrap();
            i += 1;

            let height = lines[i].parse::<f32>().unwrap();
            i += 1;

            let resolution_y = lines[i].parse::<u32>().unwrap();
            i += 1;

            let resolution_x = lines[i].parse::<u32>().unwrap();
            i += 1;
    
            let mut led_positions: Vec<Option<ScreenCoord>> = Vec::new();
    
            for _ in 0..N_LEDS {
                led_positions.push(None);
            }
    
            while i < lines.len() && lines[i].len() > 1 {
                let tokens = lines[i].split(": ").collect::<Vec<&str>>();
    
                let led_i = tokens[0].parse::<i32>().unwrap();
    
                let coords = tokens[1].split(", ").collect::<Vec<&str>>();
    
                let x = coords[1].parse().unwrap();
                let y = coords[0].parse().unwrap();
    
                i += 1;
    
                led_positions[led_i as usize] = Some(ScreenCoord { x, y });
            }
    
            i += 1;
    
            self.captures.push(LEDCapture { theta, radius, height, resolution_x, resolution_y, led_positions });
        }    
    }    

    fn init_camera() -> Camera {
        let index = CameraIndex::Index(CAMERA_INDEX); 
        let requested: RequestedFormat<'_> = RequestedFormat::new::<RgbFormat>(RequestedFormatType::Closest(CameraFormat::new(Resolution::new(1920, 1080), FrameFormat::MJPEG, 30)));
        let camera = Camera::new(index, requested).unwrap();
    
        println!("Frame rate is: {}", camera.frame_rate());

        camera
    }

    pub async fn capture_leds(&mut self, path: &str, theta: f32, radius: f32, height: f32, is_cw: bool) -> LEDCapture {        
        
        let mut led_positions = Vec::new();
        let mut theta = theta;

        if is_cw {
            theta *= -1.0;
        }

        self.camera.as_mut().unwrap().open_stream().unwrap();

        for i in 0..N_LEDS {
            led_positions.push(self.capture_led(i).await);
        }

        self.camera.as_mut().unwrap().stop_stream().unwrap();

        let mut file = std::fs::OpenOptions::new().create(true).append(true).open(path).unwrap();

        let resolution_x = self.camera.as_ref().unwrap().resolution().width();
        let resolution_y = self.camera.as_ref().unwrap().resolution().height();

        writeln!(file, "{}", theta).unwrap();
        writeln!(file, "{}", radius).unwrap();
        writeln!(file, "{}", height).unwrap();
        writeln!(file, "{}", resolution_y).unwrap();
        writeln!(file, "{}", resolution_x).unwrap();

        for i in 0..N_LEDS {
            if let Some(pos) = &led_positions[i as usize] {
                writeln!(file, "{}: {}, {}", i, pos.x, pos.y).unwrap();
            }
        }

        writeln!(file).unwrap();

        file.flush().unwrap();

        LEDCapture { led_positions, theta, radius, resolution_x, resolution_y, height }
    }

    async fn capture_led(&mut self, led_i: u32) -> Option<ScreenCoord> {
        Self::write_led(led_i, true).await;
        let on_frame = self.get_frame();

        Self::write_led(led_i, false).await;
        let off_frame = self.get_frame();

        let mut avg_x = 0;
        let mut avg_y = 0;
        let mut n_bright = 0;

        if self.save_debug_pictures && led_i % 10 == 0 {
            /* Calculate difference between on and off frames and put into unfiltered buffer */
            //let mut unfiltered = ImageBuffer::new(on_frame.width(), on_frame.height());
            //let mut filtered = ImageBuffer::new(on_frame.width(), on_frame.height());
            
            on_frame.save(format!("images/on-{}.png", led_i)).unwrap();
            //off_frame.save(format!("images/off-{}.png", led_i)).unwrap();
            /* 
            for x in 0..on_frame.width() {
                for y in 0..on_frame.height() {
                    let on_pixel = on_frame.get_pixel(x, y);
                    let off_pixel = off_frame.get_pixel(x, y);

                    let on_brightness = Self::get_brightness(*on_pixel);
                    let off_brightness = Self::get_brightness(*off_pixel);

                    let diff = (on_brightness as i16 - off_brightness as i16).max(0) as u8;

                    unfiltered.put_pixel(x, y, Rgb([diff, diff, diff]));

                    if diff >= BRIGHTNESS_THRESHOLD as u8 {
                        filtered.put_pixel(x, y, Rgb([255, 255, 255]));
                    } else {
                        filtered.put_pixel(x, y, Rgb([0 as u8, 0, 0]));
                    }
                }
            }*/

            //unfiltered.save(format!("images/unfiltered-{}.png", led_i)).unwrap();
            //filtered.save(format!("images/filtered-{}.png", led_i)).unwrap();
        }

        for x in 0..on_frame.width() {
            for y in 0..on_frame.height() {
                let on_pixel = on_frame.get_pixel(x, y);
                let off_pixel = off_frame.get_pixel(x, y);

                let on_brightness = Self::get_brightness(*on_pixel);
                let off_brightness = Self::get_brightness(*off_pixel);

                let diff = on_brightness as i16 - off_brightness as i16;

                if diff >= BRIGHTNESS_THRESHOLD as i16 {
                    avg_x += x;
                    avg_y += y;
                    n_bright += 1;
                }
            }
        }

        avg_x /= max(n_bright, 1);
        avg_y /= max(n_bright, 1);

        let tmp_x = avg_x;
        let tmp_y = avg_y;

        //rotate
        avg_x = tmp_y;
        avg_y = off_frame.width() - tmp_x;

        if n_bright <= 10 {
            None
        } else {
            println!("{}: {}, {}", led_i, avg_x, avg_y);
            Some(ScreenCoord { x: avg_x, y: avg_y })
        }
    }

    async fn write_led(led_i: u32, state: bool) {
        let client = reqwest::Client::new();

        loop {
            let mut bytes: Vec<u8> = Vec::new();

            bytes.push(0x03); //Set LED effect id
            bytes.push(0x00); //Set LED effect version
            
            for byte in led_i.to_le_bytes().iter() {
                bytes.push(*byte);
            }

            for _ in 0..3 {
                bytes.push(if state { 255 } else { 0 });
            }

            let n_bytes = bytes.len();

            let res = client.post("http://tree.local/uart")
                .body(bytes)
                .header("Content-Type", "application/octet-stream")
                .header("Content-Length", n_bytes.to_string())
                .send().await;

            match res {
                Ok(_) => break,
                Err(err) => {
                    println!("Error sending LED command: {}. Retrying...", err);
                    thread::sleep(Duration::from_millis(100));
                },
            }
        }
    }
    
    fn get_brightness(pixel: Rgb<u8>) -> u16 {
        let Rgb([r, g, b]) = pixel;

        let c_max = max(r, max(g, b)) as u16;
        let c_min = min(r, min(g, b)) as u16;
        
        (c_max as u16 + c_min as u16) / 2
    }

    fn get_frame(&mut self) -> ImageBuffer<Rgb<u8>, Vec<u8>> {
        let camera = self.camera.as_mut().unwrap();

        /* Discard first few frames */
        for _ in 0..5 {
            camera.frame();
        }

        let frame = camera.frame().unwrap();
        let decoded = frame.decode_image::<RgbFormat>().unwrap();
        
        decoded
    }
}