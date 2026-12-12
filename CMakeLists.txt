cmake_minimum_required(VERSION 4.4.3)
project(simple_raytracer VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 20)

add_executable(simple_raytracer
main.cpp
vec3.h
color.h
ray.h
hittable.h
sphere.h
hittable_list.h
rtutil.h
interval.h
camera.h
material.h
)