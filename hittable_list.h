#pragma once


#include "hittable.h"

#include <vector>

class hittable_list : public hittable {
public:
    std::vector<std::shared_ptr<hittable>> objects;

    hittable_list() {}
    hittable_list(std::shared_ptr<hittable> object) { add(object); }

    void clear() { objects.clear(); }

    void add(std::shared_ptr<hittable> object) {
        objects.push_back(std::move(object));
    }

    bool hit(const ray& r,interval ray_t, hit_record& rec)const override {

        hit_record temp_rec;
        bool hit_anything = false;
        auto closes_so_far = ray_t.max;

        for (const auto& object : objects) {
            if (object->hit(r, interval(ray_t.min, closes_so_far), temp_rec)) {
                hit_anything = true;
                closes_so_far = temp_rec.t;
                rec = temp_rec;
            }
        }



        return hit_anything;
    }


};