mod led_capture;
mod lin_alg;

use led_capture::{CaptureController, LEDCapture, ScreenCoord};
use lin_alg::{Line3D, Matrix3, Vec3};

use std::{cmp::max, f32::consts::PI, io::Write};

const CAMERA_INDEX: u32 = 2;
const CAMERA_FOV: f32 = 70.44;

const N_LEDS: u32 = 500;

struct LocalizerResult {
    led_positions: Vec<Option<Vec3>>,
    lines: Vec<Vec<Line3D>>,
}

#[tokio::main]
async fn main() {
    println!("1. Do captures");
    println!("2. Localize LEDs");

    let mut input = String::new();
    std::io::stdin().read_line(&mut input).unwrap();

    match input.trim() {
        "1" => do_captures().await,
        "2" => do_localization(),
        _ => println!("Invalid input"),
    }
}

async fn do_captures() {
    let mut retake = true;
    let mut is_cw = false;
    let mut theta = 0.0;

    println!("Enter radius:");
    let mut input = String::new();
    std::io::stdin().read_line(&mut input).unwrap();

    let radius = input.trim().parse().unwrap();

    println!("Enter height:");
    input = String::new();
    std::io::stdin().read_line(&mut input).unwrap();

    let height: f32 = input.trim().parse().unwrap();

    println!("Enter theta (degrees counter-clockwise):");
    input = String::new();
    std::io::stdin().read_line(&mut input).unwrap();

    theta = input.trim().parse().unwrap();


    let mut capture_controller = CaptureController::new(true);

    while retake {
        capture_controller.capture_leds("captures.txt", theta, radius, height, is_cw).await;

        println!("Would you like to retake the image? (y/n):");
        input = String::new();
        std::io::stdin().read_line(&mut input).unwrap();

        retake = input.trim() == "y";

        if retake {
            println!("Enter new theta:");
            input = String::new();
            std::io::stdin().read_line(&mut input).unwrap();

            theta = input.trim().parse().unwrap();

            println!("Enter rotation sense (cw/ccw):");
            input = String::new();
            std::io::stdin().read_line(&mut input).unwrap();

            is_cw = input.trim() == "cw";
        }
    }
}

fn do_localization() {
    let capture_controller = CaptureController::new_from_file("captures.txt");

    let localizer_result = localize_leds(capture_controller.captures);

    save_lines(&localizer_result, "lines.bin");

    /*
    let prev_position = Vec3 { x: 0.0, y: 0.0, z: 0.0 };
    for i in 0..N_LEDS {
        if let Some(postition) = &localizer_result.led_positions[i as usize] {
            prev_position = postition.clone();
        } else {
            let mut j = i;

            while localizer_result.led_positions[j as usize].is_none() {
                j = j + 1;
            }

            let pos_1 = prev_position.clone();
            let pos_2 = localizer_result.led_positions[j as usize].clone().unwrap();

            for k in i..j {
                let t = (k - i) as f32 / (j - i) as f32;
                let x = pos_1.x + (pos_2.x - pos_1.x) * t;
                let y = pos_1.y + (pos_2.y - pos_1.y) * t;
                let z = pos_1.z + (pos_2.z - pos_1.z) * t;

                localizer_result.led_positions[k as usize] = Some(Vec3 { x, y, z });
            }
        }
    }
    */

    for i in 0..N_LEDS {
        if let Some(led) = &localizer_result.led_positions[i as usize] {
            println!("{{{}, {}, {}}},", led.x, led.y, led.z);
        } else {
            println!("{{0, 0, 0}},");
        }
    }
}

fn save_lines(localizer_result: &LocalizerResult, path: &str) {
    let mut file = std::fs::File::create(path).unwrap();

    let mut n_lines: i32 = 0;

    for lines in &localizer_result.lines {
        n_lines += lines.len() as i32;
    }

    file.write_all(&n_lines.to_ne_bytes()).unwrap();

    for (i, lines) in localizer_result.lines.iter().enumerate() {
        for line in lines {
            write_line(&mut file, &line, 0.0, i as i32);
        }
    }
}

fn get_mad(data: &Vec<f32>) -> f32 {
    let mean = data.iter().sum::<f32>() / data.len() as f32;

    let mut mad = 0.0;

    for val in data {
        mad += (val - mean).abs();
    }

    mad / data.len() as f32
}

fn get_quantile(data: &Vec<f32>, quantile: f32) -> f32 {
    if data.len() == 0 {
        return 0.0;
    }

    if data.len() == 1 {
        return data[0];
    }

    let mut sorted = data.clone();

    sorted.sort_by(|a, b| a.partial_cmp(b).unwrap());

    let tgt_index = quantile * sorted.len() as f32;
    let low_index = tgt_index.floor() as usize;
    let high_index = tgt_index.ceil() as usize;

    let low = sorted[low_index];
    let high = sorted[high_index];

    let t = tgt_index - low_index as f32;

    low + t * (high - low)
}

fn write_line(file: &mut std::fs::File, line: &Line3D, err: f32, i: i32) {
    let p = &line.p;
    let v = &line.v;

    /* write in binary */

    /* origin point */
    file.write_all(&p.x.to_ne_bytes()).unwrap();
    file.write_all(&p.y.to_ne_bytes()).unwrap();
    file.write_all(&p.z.to_ne_bytes()).unwrap();

    /* direction vector */
    file.write_all(&v.x.to_ne_bytes()).unwrap();
    file.write_all(&v.y.to_ne_bytes()).unwrap();
    file.write_all(&v.z.to_ne_bytes()).unwrap();

    /* error */
    //file.write_all(&err.to_ne_bytes()).unwrap();

    /* index of led this line corresponds to */
    file.write_all(&i.to_ne_bytes()).unwrap();
}

fn screen_coord_to_line(coord: &ScreenCoord, radius: f32, height: f32, theta: f32, resolution_x: u32, resolution_y: u32) -> Line3D {
    let half_width = resolution_x as f32 / 2.0;
    let half_height = resolution_y as f32 / 2.0;
    let screen_depth = half_width / (CAMERA_FOV / 2.0).to_radians().tan();
    
    let x = coord.x as f32 - half_width;
    let y = half_height - coord.y as f32;

    let p = Vec3 {
        x: theta.cos() * radius,
        y: theta.sin() * radius,
        z: height
    };

    let tangent = Vec3 {
        x: -theta.sin(),
        y: theta.cos(),
        z: 0.0
    };
    
    let normal = Vec3 {
        x: -tangent.y,
        y: tangent.x,
        z: 0.0
    };

    let tangential_component = tangent.scale_by(x);
    let normal_component = normal.scale_by(screen_depth);
    let vertical_component = Vec3 {
        x: 0.0,
        y: 0.0,
        z: y
    };

    let v = tangential_component.add(&normal_component).add(&vertical_component).normalized();

    Line3D { p, v }
}

fn remove_outliers(lines: &[Line3D]) -> Vec<Line3D> {
    let mut dists = Vec::new();

    let mut other_lines: Vec<Line3D> = lines.to_vec();

    let mut max_dist = 0.0;

    for i in 0..lines.len() {
        other_lines.remove(i);

        let intersection_without = least_squares_intersection(&other_lines);

        other_lines.insert(i, lines[i].clone());

        let intersection_with = least_squares_intersection(&lines);

        let dist = Vec3::sub(&intersection_without, &intersection_with).norm();
        dists.push(dist);

        println!("Line dist {dist}");

        if dist > max_dist {
            max_dist = dist;
        }
    }

    let mut new_lines = Vec::new();

    for (i, line) in lines.iter().enumerate() {
        if dists[i] < max_dist {
            new_lines.push(line.clone());
        }
    }

    new_lines
}

//https://stackoverflow.com/questions/48154210/3d-point-closest-to-multiple-lines-in-3d-space
fn least_squares_intersection(lines: &[Line3D]) -> Vec3 {
    let mut mat = Matrix3 {
        m_11: 0.0, m_12: 0.0, m_13: 0.0,
        m_21: 0.0, m_22: 0.0, m_23: 0.0,
        m_31: 0.0, m_32: 0.0, m_33: 0.0,
    };

    let mut b = Vec3 { x: 0.0, y: 0.0, z: 0.0 };
    
    for line in lines {
        let p = line.p.clone();
        let v = line.v.clone();

        let row_1 = v.scale_by(v.x).sub(&Vec3 {x: 1.0, y: 0.0, z: 0.0}.scale_by(v.sqr_norm()));
        let row_2 = v.scale_by(v.y).sub(&Vec3 {x: 0.0, y: 1.0, z: 0.0}.scale_by(v.sqr_norm()));
        let row_3 = v.scale_by(v.z).sub(&Vec3 {x: 0.0, y: 0.0, z: 1.0}.scale_by(v.sqr_norm()));

        mat.m_11 += row_1.x;
        mat.m_12 += row_1.y;
        mat.m_13 += row_1.z;

        mat.m_21 += row_2.x;
        mat.m_22 += row_2.y;
        mat.m_23 += row_2.z;

        mat.m_31 += row_3.x;
        mat.m_32 += row_3.y;
        mat.m_33 += row_3.z;

        b = b.add(&v.scale_by(Vec3::dot(&p, &v)));
        b = b.add(&p.scale_by(-v.sqr_norm()));
    }

    let inv = mat.inverse();
    inv.mult(&b)
}

fn localize_leds(captures: Vec<LEDCapture>) -> LocalizerResult {
    let mut led_positions = Vec::new();
    let mut all_lines = Vec::new();

    for i in 0..(N_LEDS as usize) {
        let mut lines: Vec<Line3D> = Vec::new();
        
        for capture in &captures {
            if let Some(led) = &capture.led_positions[i] {
                let line = screen_coord_to_line(led, capture.radius, capture.height, capture.theta, capture.resolution_x, capture.resolution_y);
                
                lines.push(line);
            }
        }

        println!("LED {}", i);
        
        if lines.len() >= 3 {
            lines = remove_outliers(&lines);     
        }

        if lines.len() >= 3 {
            led_positions.push(Some(least_squares_intersection(&lines)));
        } else {
            led_positions.push(None);
        }

        
        all_lines.push(lines);
    }

    LocalizerResult { led_positions, lines: all_lines }
}