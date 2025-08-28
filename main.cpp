#include <iostream>
#include <fstream>
#include <vector>
#include <memory>
#include <cmath>
#include <limits>

struct Vec3 {
    double x, y, z;
    Vec3 operator+(const Vec3& v) const { return {x + v.x, y + v.y, z + v.z}; }
    Vec3 operator-(const Vec3& v) const { return {x - v.x, y - v.y, z - v.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(double s) const { return {x / s, y / s, z / s}; }
    double dot(const Vec3& v) const { return x*v.x + y*v.y + z*v.z; }
    Vec3 normalized() const {
        double mag = std::sqrt(x*x + y*y + z*z);
        return {x/mag, y/mag, z/mag};
    }
};

struct Ray {
    Vec3 origin, direction;
    Vec3 at(double t) const { return origin + direction * t; }
};

struct HitRecord {
    double t;
    Vec3 point;
    Vec3 normal;
    Vec3 color;
};

class Hittable {
public:
    virtual bool hit(const Ray& r, double t_min, double t_max, HitRecord& rec) const = 0;
};

class Sphere : public Hittable {
public:
    Vec3 center;
    double radius;
    Vec3 color;

    Sphere(Vec3 c, double r, Vec3 col) : center(c), radius(r), color(col) {}

    bool hit(const Ray& r, double t_min, double t_max, HitRecord& rec) const override {
        Vec3 oc = r.origin - center;
        double a = r.direction.dot(r.direction);
        double b = oc.dot(r.direction);
        double c = oc.dot(oc) - radius*radius;
        double discriminant = b*b - a*c;
        if (discriminant > 0) {
            double root = std::sqrt(discriminant);
            double temp = (-b - root) / a;
            if (temp < t_max && temp > t_min) {
                rec.t = temp;
                rec.point = r.at(temp);
                rec.normal = (rec.point - center) / radius;
                rec.color = color;
                return true;
            }
            temp = (-b + root) / a;
            if (temp < t_max && temp > t_min) {
                rec.t = temp;
                rec.point = r.at(temp);
                rec.normal = (rec.point - center) / radius;
                rec.color = color;
                return true;
            }
        }
        return false;
    }
};

class XYRect : public Hittable {
public:
    double x0, x1, y0, y1, k;
    Vec3 color;

    XYRect(double _x0, double _x1, double _y0, double _y1, double _k, Vec3 col) :
        x0(_x0), x1(_x1), y0(_y0), y1(_y1), k(_k), color(col) {}

    bool hit(const Ray& r, double t_min, double t_max, HitRecord& rec) const override {
        double t = (k - r.origin.z) / r.direction.z;
        if (t < t_min || t > t_max) return false;
        double x = r.origin.x + t * r.direction.x;
        double y = r.origin.y + t * r.direction.y;
        if (x < x0 || x > x1 || y < y0 || y > y1) return false;
        rec.t = t;
        rec.point = r.at(t);
        rec.normal = Vec3{0, 0, 1};
        rec.color = color;
        return true;
    }
};

class HittableList : public Hittable {
public:
    std::vector<std::shared_ptr<Hittable>> objects;
    void add(std::shared_ptr<Hittable> obj) { objects.push_back(obj); }

    bool hit(const Ray& r, double t_min, double t_max, HitRecord& rec) const override {
        HitRecord temp;
        bool hit_anything = false;
        double closest = t_max;
        for (const auto& obj : objects) {
            if (obj->hit(r, t_min, closest, temp)) {
                hit_anything = true;
                closest = temp.t;
                rec = temp;
            }
        }
        return hit_anything;
    }
};

Vec3 ray_color(const Ray& r, const HittableList& world) {
    HitRecord rec;
    if (world.hit(r, 0.001, std::numeric_limits<double>::max(), rec))
        return rec.color;
    return {0.1, 0.1, 0.15};
}

int main() {
    const int image_width = 400, image_height = 200;

    std::cout << "Render:\n1. Sphere\n2. Square\nChoose (1/2): ";
    int option;
    std::cin >> option;

    HittableList world;
    Vec3 purple = {0.6, 0.2, 0.7};

    if (option == 1)
        world.add(std::make_shared<Sphere>(Vec3{0, 0, -1}, 0.5, purple));
    else if (option == 2)
        world.add(std::make_shared<XYRect>(-0.5, 0.5, -0.5, 0.5, -1, purple));
    else return 1;

    Vec3 origin{0, 0, 1};
    Vec3 lower_left{-2, -1, -1};
    Vec3 horizontal{4, 0, 0};
    Vec3 vertical{0, 2, 0};

    std::ofstream out("out.ppm");
    out << "P3\n" << image_width << " " << image_height << "\n255\n";

    for (int j = image_height - 1; j >= 0; --j) {
        for (int i = 0; i < image_width; ++i) {
            double u = double(i) / (image_width - 1);
            double v = double(j) / (image_height - 1);
            Vec3 dir = (lower_left + horizontal * u + vertical * v) - origin;
            dir = dir.normalized();
            Ray r{origin, dir};
            Vec3 c = ray_color(r, world);
            out << int(255.999 * c.x) << ' '
                << int(255.999 * c.y) << ' '
                << int(255.999 * c.z) << '\n';
        }
    }

    out.close();
    std::cout << "Image saved to out.ppm\n";
    return 0;
}
