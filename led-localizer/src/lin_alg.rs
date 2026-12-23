pub struct Matrix3 {
    pub m_11: f32, pub m_12: f32, pub m_13: f32,
    pub m_21: f32, pub m_22: f32, pub m_23: f32,
    pub m_31: f32, pub m_32: f32, pub m_33: f32,
}

impl Matrix3 {
    pub fn det(&self) -> f32 {
        self.m_11 * (self.m_22 * self.m_33 - self.m_23 * self.m_32) -
        self.m_12 * (self.m_21 * self.m_33 - self.m_23 * self.m_31) +
        self.m_13 * (self.m_21 * self.m_32 - self.m_22 * self.m_31)
    }

    pub fn inverse(&self) -> Matrix3 {
        let det = self.det();

        Matrix3 {
            m_11: (self.m_22 * self.m_33 - self.m_23 * self.m_32) / det,
            m_12: (self.m_13 * self.m_32 - self.m_12 * self.m_33) / det,
            m_13: (self.m_12 * self.m_23 - self.m_13 * self.m_22) / det,
            m_21: (self.m_23 * self.m_31 - self.m_21 * self.m_33) / det,
            m_22: (self.m_11 * self.m_33 - self.m_13 * self.m_31) / det,
            m_23: (self.m_13 * self.m_21 - self.m_11 * self.m_23) / det,
            m_31: (self.m_21 * self.m_32 - self.m_22 * self.m_31) / det,
            m_32: (self.m_12 * self.m_31 - self.m_11 * self.m_32) / det,
            m_33: (self.m_11 * self.m_22 - self.m_12 * self.m_21) / det,
        }
    }

    pub fn mult(&self, other: &Vec3) -> Vec3 {
        Vec3 {
            x: self.m_11 * other.x + self.m_12 * other.y + self.m_13 * other.z,
            y: self.m_21 * other.x + self.m_22 * other.y + self.m_23 * other.z,
            z: self.m_31 * other.x + self.m_32 * other.y + self.m_33 * other.z,
        }
    }
}

#[derive(Debug, Clone)]
pub struct Line3D {
    pub p: Vec3,
    pub v: Vec3,
}

impl Line3D {
    pub fn dist_to_point(&self, p: &Vec3) -> f32 {
        let to_p = p.sub(&self.p);
        let norm_dir = self.v.normalized();
        let dist = Vec3::cross(&to_p, &norm_dir).norm();

        dist
    }

    pub fn dist_to_line(&self, other: &Line3D) -> f32 {
        let n = Vec3::cross(&self.v, &other.v);

        if n.norm() == 0.0 {
            return self.dist_to_point(&other.p);
        }

        let r = Vec3::sub(&self.p, &other.p);

        let dist = Vec3::dot(&r, &n) / n.norm();

        dist
    }
}

#[derive(Debug, Clone)]
pub struct Vec3 {
    pub x: f32,
    pub y: f32,
    pub z: f32,
}

impl Vec3 {
    pub fn cross(a: &Vec3, b: &Vec3) -> Vec3 {
        Vec3 {
            x: a.y * b.z - a.z * b.y,
            y: a.z * b.x - a.x * b.z,
            z: a.x * b.y - a.y * b.x,
        }
    }

    pub fn dot(a: &Vec3, b: &Vec3) -> f32 {
        a.x * b.x + a.y * b.y + a.z * b.z
    }

    pub fn add(&self, other: &Vec3) -> Vec3 {
        Vec3 {
            x: self.x + other.x,
            y: self.y + other.y,
            z: self.z + other.z,
        }
    }

    pub fn sub(&self, other: &Vec3) -> Vec3 {
        Vec3 {
            x: self.x - other.x,
            y: self.y - other.y,
            z: self.z - other.z,
        }
    }

    pub fn sqr_norm(&self) -> f32 {
        self.x * self.x + self.y * self.y + self.z * self.z
    }

    pub fn norm(&self) -> f32 {
        (self.x * self.x + self.y * self.y + self.z * self.z).sqrt()
    }

    pub fn normalized(&self) -> Vec3 {
        let norm = self.norm();
        Vec3 {
            x: self.x / norm,
            y: self.y / norm,
            z: self.z / norm,
        }
    }

    pub fn scale_by(&self, scalar: f32) -> Vec3 {
        Vec3 {
            x: self.x * scalar,
            y: self.y * scalar,
            z: self.z * scalar,
        }
    }

}