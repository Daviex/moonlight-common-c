// Exercise the production motion event entry point's argument validation.
// Type 0 used to pass a one-sided int comparison and index the sensor state at [-1].
#include "../src/InputStream.c"

static int checks, failures;
static void check(int ok, const char* text) { ++checks; printf("%s %s\n", ok ? "PASS" : "FAIL", text); failures += !ok; }

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    memcpy(AppVersionQuad, (int[]){7, 1, 431, 0}, sizeof(AppVersionQuad));
    SunshineFeatureFlags = LI_FF_CONTROLLER_TOUCH_EVENTS;
    if (initializeInputStream() != 0) return 2;
    initialized = true;

    check(LiSendControllerMotionEvent(0, 0, 1.0f, 2.0f, 3.0f) == -3, "motion type 0 is rejected");
    check(LiSendControllerMotionEvent(0, MAX_MOTION_EVENTS + 1, 1.0f, 2.0f, 3.0f) == -3, "motion type past the last is rejected");
    check(LiSendControllerMotionEvent(0, 255, 1.0f, 2.0f, 3.0f) == -3, "motion type 255 is rejected");
    check(LiSendControllerMotionEvent(3, LI_MOTION_TYPE_ACCEL, 1.0f, 2.0f, 3.0f) == 0, "accelerometer event is queued");
    check(LiSendControllerMotionEvent(3, LI_MOTION_TYPE_GYRO, 4.0f, 5.0f, 6.0f) == 0, "gyroscope event is queued");
    check(currentGamepadSensorState[3][LI_MOTION_TYPE_GYRO - 1].x == 4.0f &&
          currentGamepadSensorState[3][LI_MOTION_TYPE_ACCEL - 1].z == 3.0f, "events land in their own slots");
    check(currentGamepadSensorState[2][MAX_MOTION_EVENTS - 1].x == 0.0f, "the neighbouring controller's state is untouched");

    // The upstream API now takes uint8_t, avoiding the old signed-modulo
    // underflow. Cover its full domain, including values a negative caller
    // would convert to, against both hosts' supported controller ranges.
    for (unsigned sunshine = 0; sunshine < 2; ++sunshine) {
        const unsigned controllerCount = sunshine ? MAX_GAMEPADS : 4;
        const uint16_t expectedMask = sunshine ? UINT16_MAX : 0xF;
        int errors = 0;
        AppVersionQuad[3] = sunshine ? -1 : 0;
        for (unsigned controller = 0; controller <= UINT8_MAX; ++controller) {
            const unsigned slot = controller % controllerCount;
            int result = LiSendMultiControllerEvent((uint8_t)controller, UINT16_MAX,
                                                    0, 0, 0, (short)controller, 0, 0, 0);
            PPACKET_HOLDER holder = currentQueuedControllerPacket[slot];
            errors += result != 0 || holder == NULL;
            if (holder != NULL) {
                errors += holder->packet.multiController.controllerNumber != LE16(slot);
                errors += (uint16_t)holder->packet.multiController.activeGamepadMask != LE16(expectedMask);
                errors += holder->packet.multiController.leftStickX != LE16(controller);
            }
        }
        check(errors == 0, sunshine ? "all uint8 controller numbers map safely to Sunshine slots and mask"
                                   : "all uint8 controller numbers map safely to GFE slots and mask");
    }

    AppVersionQuad[3] = -1; // Sunshine carries the high half of the button word.
    const int clicks = LEFT_PAD_CLICK_FLAG | RIGHT_TRIGGER_CLICK_FLAG;
    check(LiSendMultiControllerEvent(2, 4, clicks | TOUCHPAD_FLAG, 255, 0, 0, 0, 0, 0) == 0,
          "physical SC2026 clicks are queued");
    PPACKET_HOLDER pressed = currentQueuedControllerPacket[2];
    check(pressed && pressed->packet.multiController.buttonFlags2 == LE16((short)((clicks | TOUCHPAD_FLAG) >> 16)),
          "pad and trigger clicks survive the high button word");
    check(LiSendMultiControllerEvent(2, 4, 0, 255, 0, 0, 0, 0, 0) == 0 &&
          currentQueuedControllerPacket[2] != pressed && pressed->packet.multiController.buttonFlags2 != 0,
          "physical click release cannot coalesce away a press with unchanged analog triggers");

    initialized = false;
    // No sender thread is started by this fixture; close both queues explicitly.
    LbqSignalQueueShutdown(&packetHolderFreeList);
    LbqSignalQueueShutdown(&packetQueue);
    destroyInputStream();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
