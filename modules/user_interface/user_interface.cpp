//=====[Libraries]=============================================================

#include "mbed.h"
#include "arm_book_lib.h"

#include "user_interface.h"

#include "code.h"
#include "siren.h"
#include "smart_home_system.h"
#include "fire_alarm.h"
#include "date_and_time.h"
#include "temperature_sensor.h"
#include "gas_sensor.h"
#include "matrix_keypad.h"
#include "display.h"

//=====[Declaration of private defines]========================================

#define MINUTE_REFRESH_TIME_MS 60000
#define DISPLAY_TIME_MS 5000  // for how long the temp and gas and alarm status is shown for 

//=====[Declaration of private data types]=====================================

//=====[Declaration and initialization of public global objects]===============

DigitalOut incorrectCodeLed(LED3);
DigitalOut systemBlockedLed(LED2);

//=====[Declaration of external public global variables]=======================

//=====[Declaration and initialization of public global variables]=============

char codeSequenceFromUserInterface[CODE_NUMBER_OF_KEYS];

//=====[Declaration and initialization of private global variables]============

static bool incorrectCodeState = OFF;
static bool systemBlockedState = OFF;

static bool codeComplete = false;
static int numberOfCodeChars = 0;

static int MinuteTimer = 0;
static bool isAlarmDisplayed = false;

static int line3DisplayTimer = 0;
static int alarmDisplayTimer = 0;

//=====[Declarations (prototypes) of private functions]========================

static void userInterfaceMatrixKeypadUpdate();
static void incorrectCodeIndicatorUpdate();
static void systemBlockedIndicatorUpdate();

static void userInterfaceDisplayInit();
static void userInterfaceDisplayUpdate();

//=====[Implementations of public functions]===================================

void userInterfaceInit()
{
    incorrectCodeLed = OFF;
    systemBlockedLed = OFF;
    matrixKeypadInit( SYSTEM_TIME_INCREMENT_MS );
    userInterfaceDisplayInit();
}

void userInterfaceUpdate()
{
    userInterfaceMatrixKeypadUpdate();
    incorrectCodeIndicatorUpdate();
    systemBlockedIndicatorUpdate();
    userInterfaceDisplayUpdate();
}

bool incorrectCodeStateRead()
{
    return incorrectCodeState;
}

void incorrectCodeStateWrite( bool state )
{
    incorrectCodeState = state;
}

bool systemBlockedStateRead()
{
    return systemBlockedState;
}

void systemBlockedStateWrite( bool state )
{
    systemBlockedState = state;
}

bool userInterfaceCodeCompleteRead()
{
    return codeComplete;
}

void userInterfaceCodeCompleteWrite( bool state )
{
    codeComplete = state;
}

//=====[Implementations of private functions]==================================

static void userInterfaceMatrixKeypadUpdate()
{
    static int numberOfHashKeyReleased = 0;
    char keyReleased = matrixKeypadUpdate();
    char tempString[20];

    if( keyReleased != '\0' ) {

        if ( keyReleased == '4' ) {
            displayCharPositionWrite( 0, 2 ); // put on line 3
            if ( gasDetectorStateRead() ) {
                displayStringWrite( "Gas Det: WARNING   " );
            } else {
                displayStringWrite( "Gas Det: NORMAL    " );
            }
            line3DisplayTimer = DISPLAY_TIME_MS; // only for 5 secs
        } 
        else if ( keyReleased == '5' ) {
            displayCharPositionWrite( 0, 2 ); // put on line 3 as well
            float currentTemp = temperatureSensorReadCelsius();
            if ( overTemperatureDetectorStateRead() ) {
                sprintf(tempString, "Temp:%.0fC WARNING", currentTemp);
            } else {
                sprintf(tempString, "Temp:%.0fC NORMAL ", currentTemp);
            }
            displayStringWrite( tempString );
            line3DisplayTimer = DISPLAY_TIME_MS;
        }
        else {
            if( sirenStateRead() && !systemBlockedStateRead() ) {
                if( !incorrectCodeStateRead() ) {
                    codeSequenceFromUserInterface[numberOfCodeChars] = keyReleased;
                    numberOfCodeChars++;
                    if ( numberOfCodeChars >= CODE_NUMBER_OF_KEYS ) {
                        codeComplete = true;
                        numberOfCodeChars = 0;
                    }
                } else {
                    if( keyReleased == '#' ) {
                        numberOfHashKeyReleased++;
                        if( numberOfHashKeyReleased >= 2 ) {
                            numberOfHashKeyReleased = 0;
                            numberOfCodeChars = 0;
                            codeComplete = false;
                            incorrectCodeState = OFF;
                        }
                    }
                }
            }
        }
    }
}

static void userInterfaceDisplayInit()
{
    displayInit( DISPLAY_CONNECTION_I2C_PCF8574_IO_EXPANDER );
     
displayCharPositionWrite ( 0,0 );
    displayStringWrite( "Enter 5-digit Code " );
    displayCharPositionWrite ( 0,1 );
    displayStringWrite( "to Deactivate Alarm" );
}

static void userInterfaceDisplayUpdate()
{
// warning message trigger
    bool currentDanger = sirenStateRead();    
    if ( currentDanger && !isAlarmDisplayed ) {
        // warning message
        displayCharPositionWrite ( 0,0 );
        displayStringWrite( "WARNING: DANGER!   " );
        displayCharPositionWrite ( 0,1 );
        displayStringWrite( "Enter Code to deac " );
        isAlarmDisplayed = true;
    } else if ( !currentDanger && isAlarmDisplayed ) {
        displayCharPositionWrite ( 0,0 );
        displayStringWrite( "Enter 5-digit Code " );
        displayCharPositionWrite ( 0,1 );
        displayStringWrite( "to Deactivate Alarm" );
        isAlarmDisplayed = false;
    }

    // clear gas or temp after 5 secs
    if ( line3DisplayTimer > 0 ) {
        line3DisplayTimer = line3DisplayTimer - SYSTEM_TIME_INCREMENT_MS;
        if ( line3DisplayTimer <= 0 ) {
            displayCharPositionWrite( 0, 2 );
            displayStringWrite( "                    " ); // clear line 3 after 5 secs
        }
    }

    // clear alarm display status after 5 secs
    if ( alarmDisplayTimer > 0 ) {
        alarmDisplayTimer = alarmDisplayTimer - SYSTEM_TIME_INCREMENT_MS;
        if ( alarmDisplayTimer <= 0 ) {
            displayCharPositionWrite( 0, 3 );
            displayStringWrite( "                    " ); // Blank out line 3 after time
        }
    }

    // --- 1 Minute Interval Status ---
    MinuteTimer = MinuteTimer + SYSTEM_TIME_INCREMENT_MS; 
    
    if( MinuteTimer >= MINUTE_REFRESH_TIME_MS ) {
        MinuteTimer = 0; // Reset minute timer

        displayCharPositionWrite ( 0,3 ); // Write to Line 4
        
        if ( sirenStateRead() ) {
            displayStringWrite( "ALARM ON           " );
        } else {
            displayStringWrite( "ALARM OFF          " );
        }
        
        alarmDisplayTimer = DISPLAY_TIME_MS; //clear message after 5 seconds
    }
}

static void incorrectCodeIndicatorUpdate()
{
    incorrectCodeLed = incorrectCodeStateRead();
}

static void systemBlockedIndicatorUpdate()
{
    systemBlockedLed = systemBlockedState;
}
