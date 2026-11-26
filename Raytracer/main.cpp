#include <iostream>

#include "Application.hpp"

int main(int argc, const char * argv[]) {
    Raytracer::RaytracingParameters parameters;
    
    parameters.raysPerPixel = 1;
    parameters.bounces = 5;
    
    try {
        auto raytracer = Raytracer::Application::init(parameters, 2000, 2000);
        raytracer->loadScene("/Users/olliehale/Documents/Raytracer/Raytracer/Test.scene");
        raytracer->run();
    }
    //For development purposes mainly - errors that shouldn't happen (like renderer exceptions) are caught here
    catch (std::exception exception) {
        std::cout << "Application threw an exception" << std::endl;
        if (std::strlen(exception.what()) > 0) {
            std::cout << exception.what() << std::endl;
        }
    }
    
    //No exceptions should be thrown when this function is called
    //Allows the program to attempt to clean up after an 'unhandled' exception is thrown
    Raytracer::Application::deinit();
    
    return 0;
} 
