#include <Arduino.h>
#include <AlfredoCRSF.h>
#include <HardwareSerial.h>
#include<cmath>

// PLACEHOLDER/ARBITUARY PIN NUMBERS
#define PIN_RX 18
#define PIN_TX 17

HardwareSerial crsfSerial(1);
AlfredoCRSF crsf;

using namespace std;

double NormalizeValue(double value);
double RateProfile(double inputValue, double maxRate, double centerSensitivity, double expo);
static double MotorToWorkingValue(double value);
static double WorkingToMotorValue(double value);
static int Sign(double v);
static double Abs(double v);
static void Vec(int dx, int dy, int out[2]);
void MixRCCommands(double xInput, double yInput, double &motorInputs);
double SpinnerDirection(float yinput, bool bidirectional_spinner);

//setup channel coordination and CRSF sticks, switches, and buttons
constexpr int ARM_CHANNEL = 5;
constexpr int RIGHT_X = 1;
constexpr int RIGHT_Y = 2;
constexpr int LEFT_X = 3;
constexpr int LEFT_Y = 4;
CrsfSwitch armSwitch(ARM_CHANNEL);


// setup runs only once
void setup()
{
    

    Serial.begin(115200);
    crsfSerial.begin(CRSF_BAUDRATE, SERIAL_8N1, PIN_RX, PIN_TX);
    crsf.begin(crsfSerial);

    


    // initialize ports on ESP32
    // ex. ponMode(pin, OUTPUT or INPUT) 
}

// loop will run indefinitely
void loop()
{
    // 1. Get control data from AlfredoCRSF
    {
    crsf.update();
    armSwitch.update(crsf);

<<<<<<< HEAD
<<<<<<< HEAD
    float left_x = crsf.getAxis(LEFT_X);
    float left_y = crsf.getAxis(LEFT_Y);
    float right_x = crsf.getAxis(RIGHT_X);
    float right_y = crsf.getAxis(RIGHT_Y);
=======
        float left_x = crsf.getAxis(LEFT_X);
        float left_y = crsf.getAxis(LEFT_Y);
        float right_x = crsf.getAxis(RIGHT_X);
        float right_y = crsf.getAxis(RIGHT_Y);
=======
>>>>>>> 46ea1da094a55909d697504d7bbb8ed43f9bdfb4
        // range of [-1, 1]
        float left_x = crsf.getAxis(LEFT_X);
        float left_y = crsf.getAxis(LEFT_Y);
        float right_x = crsf.getAxis(RIGHT_X);
        float right_y = crsf.getAxis(RIGHT_Y);
>>>>>>> 510e2bddeb16c5d649faf9a8e3ec04312df42baf

    // space for declaring/ initializing variables and constants
    double *motorInputs[2]; // motorInputs[0] - left motor, motorInputs[1] - right motor

<<<<<<< HEAD
    bool armed = armSwitch.is(CrsfSwitch::UP);
    bool reversed_movement = true; //placeholder, we don't have that channel setup yet
    bool bidirectional_spinner = false; //placeholder, we don't have that channel setup yet
    }
<<<<<<< HEAD
=======
    if (reversed_movement)
    {
        left_y = -left_y
        right_y = -right_y;
=======
        bool armed = armSwitch.is(CrsfSwitch::UP);
        bool reversed_movement = true;      // placeholder, we don't have that channel setup yet
        bool bidirectional_spinner = false; // placeholder, we don't have that channel setup yet

        if (reversed_movement)
        {
            right_y = -right_y;
        }
>>>>>>> 46ea1da094a55909d697504d7bbb8ed43f9bdfb4
    }

    // 2. Basic Control Logic: if (armed), if radio connected, etc

    // 3. Send Inputs to MixRCCommands
>>>>>>> 510e2bddeb16c5d649faf9a8e3ec04312df42baf

    // 2. Basic Control Logic: if (armed), if radio connected, etc

    // 3. Send Inputs to MixRCCommands
    
    // 5. Send motor inputs to AlfredoDSHOT
    
}

// Custom functions below this line -------------------------------------------------

double NormalizeValue(double value)
{
    /*
    Forces a double into a range [1000.0, 2000.0]
    Then puts the value into a range of [0.0, 100.0]
    */

    // Forces a double into a range [1000.0, 2000.0]
    if (value < 1000)
    {
        value = 1000;
    }
    if (value > 2000)
    {
        value = 2000;
    }
<<<<<<< HEAD

    // Puts the value into a range of [0.0, 100.0]
=======
    // Lolfsfdjsdfj
    //  Puts the value into a range of [0.0, 100.0]
>>>>>>> 510e2bddeb16c5d649faf9a8e3ec04312df42baf
    value = (value - 1000) / 10;
    
    return value;
}

double RateProfile(double inputValue, double maxRate, double centerSensitivity, double expo)
{
    /*
    Applies a rate profile to an input value.
    Args:
        inputValue: input value range [0.0, 100.0]
    Returns:
        output in range [0.0, 100.0]

    Function:
    https://www.desmos.com/calculator/xuywkbmlsd
    y=C*x+(M-C)*abs(x)*(E*x^5+(1-E)*x)
    */
    double expoMult;
    double output;

    // keeps value of expo in range [0.0, 1.0]
    if((expo < 0) || (expo > 1)) {
        if(expo < 0) {
            expo = 0;
        }
        if(expo > 1) {
            expo = 1;
        }
    }

    // keeps value of maxRate, inputValue, and centerSensitivity in range [0.0, 100.0]
    if((maxRate < 0) || (maxRate > 100)) {
        if(maxRate < 0) {
            maxRate = 0;
        }
        if(maxRate > 100) {
            maxRate = 100;
        }
    }
    if((inputValue < 0) || (inputValue > 100)) {
        if (inputValue < 0) {
            inputValue = 0;
        }
        if (inputValue > 100) {
            inputValue = 100;
        }
    }
    if((centerSensitivity < 0) || (centerSensitivity > 100)) {
        if (centerSensitivity < 0) {
            centerSensitivity = 0;
        }
        if (centerSensitivity > 100) {
            centerSensitivity = 100;
        }
    }

    // Transforms input to be in range of [-1.0, 1.0]
    inputValue = (inputValue - 50) / 50;
    
    expoMult = (expo * pow(inputValue,5) + (1-expo)*inputValue);
    output = (centerSensitivity* inputValue) +(maxRate - centerSensitivity)*abs(inputValue)*expoMult;
    // output is now in a range -100, 100

    //center output at 50
    output = (output + 100)/2;
    return output;
}
<<<<<<< HEAD

<<<<<<< HEAD
// MixRCCommands and helper functions
static double WorkingToMotorValue(double value) {
    return value * 50.0 + 50.0; // map -1..1 -> 0..100
}

static int Sign(double v) {
    return (v > 0.0) - (v < 0.0); // -1, 0, or 1
}

// Returns the (left, right) motor direction for a stick direction (dx, dy),
// where dx and dy are each -1, 0 or 1.
static void Vec(int dx, int dy, int out[2]) {
    static const int vectorTable[3][3][2] = {
        { { 0,  1}, { 1,  1}, { 1,  0} },   // dy =  1
        { {-1,  1}, { 0,  0}, { 1, -1} },   // dy =  0
        { {-1,  0}, {-1, -1}, { 0, -1} }    // dy = -1
=======

// MixRCCommands and helper functions
static double WorkingToMotorValue(double value)
{
    return value * 50.0 + 50.0; // map -1..1 -> 0..100
}

static int Sign(double v)
{
    return (v > 0.0) - (v < 0.0); // -1, 0, or 1
}

// Returns the (left, right) motor direction for a stick direction (dx, dy),
// where dx and dy are each -1, 0 or 1.
static void Vec(int dx, int dy, int out[2])
{
    static const int vectorTable[3][3][2] = {
        {{0, 1}, {1, 1}, {1, 0}},    // dy =  1
        {{-1, 1}, {0, 0}, {1, -1}},  // dy =  0
        {{-1, 0}, {-1, -1}, {0, -1}} // dy = -1
>>>>>>> 46ea1da094a55909d697504d7bbb8ed43f9bdfb4
    };
    out[0] = vectorTable[1 - dy][dx + 1][0];
    out[1] = vectorTable[1 - dy][dx + 1][1];
}

<<<<<<< HEAD
void MixRCCommands(double right_x, double right_y, double motorInputs[2]) {
=======
void MixRCCommands(double right_x, double right_y, double motorInputs[2])
{
>>>>>>> 46ea1da094a55909d697504d7bbb8ed43f9bdfb4
    /*
    x/yInput range: [-1.0, 1.0]
    motorInputs[0]: x range [0, 100]
    motorInputs[1]: y range [0, 100]
    Mapping:
        (0, 0) - bottom left corner and (100, 100) - top right corner
        (0, 0) - bottom middle/straight backwards and (100, 100) - top middle/straight forwards
    */

<<<<<<< HEAD
    if (right_x == 0.0 && right_y == 0.0) {
        motorInputs[0] = 50.0;
        motorInputs[1] = 50.0;
        return;
=======
    // MixRCCommands and helper functions
    static double WorkingToMotorValue(double value)
    {
        return value * 50.0 + 50.0; // map -1..1 -> 0..100
>>>>>>> 510e2bddeb16c5d649faf9a8e3ec04312df42baf
=======
    if (right_x == 0.0 && right_y == 0.0)
    {
        motorInputs[0] = 50.0;
        motorInputs[1] = 50.0;
        return;
>>>>>>> 46ea1da094a55909d697504d7bbb8ed43f9bdfb4
    }

    int dx = Sign(right_x);
    int dy = Sign(right_y);

    int corner[2];
    Vec(dx, dy, corner);

    bool horizontal = std::fabs(right_x) >= std::fabs(right_y);

<<<<<<< HEAD
<<<<<<< HEAD
    int side[2];
    if (horizontal) Vec(dx, 0, side);
    else            Vec(0, dy, side);
=======
            if (x == 0.0 && y == 0.0)
            {
                if (right_x == 0.0 && right_y == 0.0)
                {
                    motorInputs[0] = 50.0;
                    motorInputs[1] = 50.0;
                    return;
                }
>>>>>>> 510e2bddeb16c5d649faf9a8e3ec04312df42baf
=======
    int side[2];
    if (horizontal)
        Vec(dx, 0, side);
    else
        Vec(0, dy, side);
>>>>>>> 46ea1da094a55909d697504d7bbb8ed43f9bdfb4

    double a = horizontal ? std::fabs(right_x) : std::fabs(right_y);
    double b = horizontal ? std::fabs(right_y) : std::fabs(right_x);

    double left = side[0] * (a - b) + corner[0] * b;
    double right = side[1] * (a - b) + corner[1] * b;

<<<<<<< HEAD
                bool horizontal = std::fabs(right_x) >= std::fabs(right_y);

                int side[2];
                if (horizontal)
                    Vec(dx, 0, side);
                else
                    Vec(0, dy, side);

                double a = horizontal ? std::fabs(right_x) : std::fabs(right_y);
                double b = horizontal ? std::fabs(right_y) : std::fabs(right_x);

                double left = side[0] * (a - b) + corner[0] * b;
                double right = side[1] * (a - b) + corner[1] * b;

                motorInputs[0] = WorkingToMotorValue(left);
                motorInputs[1] = WorkingToMotorValue(right);
            }
=======
    motorInputs[0] = WorkingToMotorValue(left);
    motorInputs[1] = WorkingToMotorValue(right);
}
>>>>>>> 46ea1da094a55909d697504d7bbb8ed43f9bdfb4
