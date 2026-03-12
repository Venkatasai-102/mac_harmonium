#include <IOKit/hid/IOHIDManager.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>

static IOHIDDeviceRef findSensor(void) {
    IOHIDManagerRef manager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    if (!manager) return NULL;

    if (IOHIDManagerOpen(manager, kIOHIDOptionsTypeNone) != kIOReturnSuccess) {
        CFRelease(manager);
        return NULL;
    }

    CFMutableDictionaryRef matching = CFDictionaryCreateMutable(
        kCFAllocatorDefault, 4,
        &kCFTypeDictionaryKeyCallBacks,
        &kCFTypeDictionaryValueCallBacks
    );

    int vendor    = 0x05AC;
    int product   = 0x8104;
    int usagePage = 0x0020;
    int usage     = 0x008A;

    CFDictionarySetValue(matching, CFSTR("VendorID"),  CFNumberCreate(NULL, kCFNumberIntType, &vendor));
    CFDictionarySetValue(matching, CFSTR("ProductID"), CFNumberCreate(NULL, kCFNumberIntType, &product));
    CFDictionarySetValue(matching, CFSTR("UsagePage"), CFNumberCreate(NULL, kCFNumberIntType, &usagePage));
    CFDictionarySetValue(matching, CFSTR("Usage"),     CFNumberCreate(NULL, kCFNumberIntType, &usage));

    IOHIDManagerSetDeviceMatching(manager, matching);
    CFRelease(matching);

    CFSetRef devices = IOHIDManagerCopyDevices(manager);
    IOHIDDeviceRef device = NULL;

    if (devices && CFSetGetCount(devices) > 0) {
        CFIndex count = CFSetGetCount(devices);
        const void **array = malloc(sizeof(void *) * count);
        CFSetGetValues(devices, array);

        for (CFIndex i = 0; i < count; i++) {
            IOHIDDeviceRef testDevice = (IOHIDDeviceRef)array[i];
            if (IOHIDDeviceOpen(testDevice, kIOHIDOptionsTypeNone) == kIOReturnSuccess) {
                uint8_t report[8] = {0};
                CFIndex len = sizeof(report);
                IOReturn res = IOHIDDeviceGetReport(testDevice, kIOHIDReportTypeFeature, 1, report, &len);
                if (res == kIOReturnSuccess && len >= 3) {
                    device = (IOHIDDeviceRef)CFRetain(testDevice);
                    IOHIDDeviceClose(testDevice, kIOHIDOptionsTypeNone);
                    break;
                }
                IOHIDDeviceClose(testDevice, kIOHIDOptionsTypeNone);
            }
        }
        free(array);
    }

    if (devices) CFRelease(devices);
    IOHIDManagerClose(manager, kIOHIDOptionsTypeNone);
    CFRelease(manager);
    return device;
}

int main(int argc, char *argv[]) {
    int json_output = 0;
    if (argc > 1 && strcmp(argv[1], "--json") == 0)
        json_output = 1;

    IOHIDDeviceRef dev = findSensor();
    if (!dev) {
        if (json_output)
            printf("{\"error\": \"no_sensor\", \"angle\": -1, \"status\": \"not_found\"}");
        else
            fprintf(stderr, "No lid angle sensor found\n");
        return 1;
    }

    if (IOHIDDeviceOpen(dev, kIOHIDOptionsTypeNone) != kIOReturnSuccess) {
        if (json_output)
            printf("{\"error\": \"open_failed\", \"angle\": -1, \"status\": \"error\"}");
        else
            fprintf(stderr, "Failed to open device\n");
        CFRelease(dev);
        return 1;
    }

    uint8_t report[8] = {0};
    CFIndex len = sizeof(report);
    IOReturn res = IOHIDDeviceGetReport(dev, kIOHIDReportTypeFeature, 1, report, &len);

    if (res == kIOReturnSuccess && len >= 3) {
        int angle = (report[2] << 8) | report[1];
        const char *status = (angle == 1) ? "docked" : "ok";
        if (json_output)
            printf("{\"angle\": %d, \"status\": \"%s\"}", angle, status);
        else
            printf("%d\n", angle);
    } else {
        if (json_output)
            printf("{\"error\": \"read_failed\", \"angle\": -1, \"status\": \"error\"}");
        else
            fprintf(stderr, "Failed to read sensor\n");
    }

    IOHIDDeviceClose(dev, kIOHIDOptionsTypeNone);
    CFRelease(dev);
    return 0;
}
