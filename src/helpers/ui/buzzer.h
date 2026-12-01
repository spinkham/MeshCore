#pragma once

#include <Arduino.h>
#include <NonBlockingRtttl.h>

/* class abstracts underlying RTTTL library 

    Just a simple implementation to start.  At the moment use same
    melody for message and discovery
    Suggest enum type for different sounds
    - on message
    - on discovery

    TODO
    - make message ring tone configurable

*/

class genericBuzzer
{
    public:
        void begin();  // set up buzzer port
        void play(const char *melody); // Generic play function
        void loop();  // loop driven-nonblocking
        void startup();  // play startup sound
        void shutdown();  // play shutdown sound
        bool isPlaying();  // returns true if a sound is still playing else false
        void quiet(bool buzzer_state);  // enables or disables the buzzer
        bool isQuiet();  // get buzzer state on/off
        void turnOn();   // unmute, with a short rising chirp as confirmation
        void turnOff();  // mute, with a short falling chirp (played while entering the muted state)

    private:
        // gemini's picks:
        const char *startup_song = "Startup:d=4,o=5,b=160:16c6,16e6,8g6";
        const char *shutdown_song = "Shutdown:d=4,o=5,b=100:8g5,16e5,16c5";

        // short confirmation chirps for turnOn()/turnOff(), useful on boards without a display
        const char *unmute_song = "Unmute:d=16,o=6,b=200:c,e,g";
        const char *mute_song = "Mute:d=16,o=6,b=200:g,e,c";

        bool _is_quiet = true;
};
