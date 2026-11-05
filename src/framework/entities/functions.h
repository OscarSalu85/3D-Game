
class HackeableObject;

class HOFunction {
public:
    std::string name;
    bool is_executable = true;

    virtual void execute(HackeableObject* owner) = 0;
};

class AccessCamera : HOFunction {
public:
    void execute(HackeableObject* owner);
};

class ToggleFan : HOFunction{
public:
    void execute(HackeableObject* owner);
};

class ControlRobot : HOFunction {
public:
    void execute(HackeableObject* owner);
};