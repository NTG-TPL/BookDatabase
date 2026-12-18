from conan import ConanFile
from conan.tools.cmake import CMake, CMakeToolchain, CMakeDeps
from conan.tools.files import copy, rmdir
from conan.tools.layout import basic_layout
import os

class BookDBConan(ConanFile):
    name = "books_db"
    version = "0.0.1"
    settings = "os", "compiler", "build_type", "arch"
    options = {"with_benchmarks": [True, False]}
    default_options = {"with_benchmarks": False}
    
    def requirements(self):
        self.requires("gtest/1.13.0")
        if self.options.with_benchmarks:
            self.requires("benchmark/1.10.0")
        self.tool_requires("cmake/3.30.0")
    
    def layout(self):
        build_type = str(self.settings.build_type).lower()
        basic_layout(self, src_folder=".", build_folder=f"build/{build_type}")
    
    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()
        
        tc = CMakeToolchain(self)
        tc.cache_variables["BOOKDB_BUILD_BENCHMARKS"] = bool(self.options.with_benchmarks)
        tc.generate()
    
    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
