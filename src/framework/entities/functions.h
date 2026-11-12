#pragma once
#include "framework/utils.h"

class HackeableObject;

class HOFunction {
public:
    HOFunction() {}; 			
    virtual ~HOFunction() {}; 
    std::string name;
    bool is_executable = true;
    bool ontop = false;

    virtual void execute(HackeableObject* owner) = 0;
};

class AccessCamera : public HOFunction {
public:
    void execute(HackeableObject* owner);
};

class ToggleFan : public HOFunction{
public:
    bool is_active = false;

    void execute(HackeableObject* owner);
};

class ControlRobot : public HOFunction {
public:
    void execute(HackeableObject* owner);
};