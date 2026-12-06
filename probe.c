#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/usb/IOUSBLib.h>
#include <IOKit/IOCFPlugIn.h>
#include <stdio.h>

// Read-only by default. Explicit configuration selection never seizes a busy device.
#include <string.h>
int main(int argc, char **argv) {
    CFMutableDictionaryRef m = IOServiceMatching(kIOUSBDeviceClassName);
    int ids[] = {0x0644, 0x8040};
    CFStringRef keys[] = {CFSTR("idVendor"), CFSTR("idProduct")};
    for (int i=0; i<2; i++) {
        CFNumberRef n=CFNumberCreate(NULL,kCFNumberIntType,&ids[i]);
        CFDictionarySetValue(m,keys[i],n);
        CFRelease(n);
    }
    io_service_t s=IOServiceGetMatchingService(kIOMainPortDefault,m);
    if (!s) { fprintf(stderr,"US-322 0644:8040 not found\n"); return 2; }
    IOCFPlugInInterface **plugin=NULL;
    IOUSBDeviceInterface650 **usb=NULL;
    SInt32 score;
    IOReturn kr=IOCreatePlugInInterfaceForService(s,kIOUSBDeviceUserClientTypeID,kIOCFPlugInInterfaceID,&plugin,&score);
    IOObjectRelease(s);
    if (kr || !plugin) return 3;
    HRESULT hr=(*plugin)->QueryInterface(plugin,CFUUIDGetUUIDBytes(kIOUSBDeviceInterfaceID650),(LPVOID*)&usb);
    (*plugin)->Release(plugin);
    if (hr || !usb) return 4;
    UInt8 count=0,speed=0;
    UInt16 version=0;
    int rc=5;
    if ((*usb)->GetNumberOfConfigurations(usb,&count) || !count ||
        (*usb)->GetDeviceReleaseNumber(usb,&version) || (*usb)->GetDeviceSpeed(usb,&speed)) goto done;
    printf("0644:8040 bcdDevice=%04x speed=%u configurations=%u\n",version,speed,count);
    UInt8 current=0;
    kr=(*usb)->GetConfiguration(usb,&current);
    printf("configuration=%u status=%08x\n",current,kr);
    if (argc>1) {
        if (argc!=2 || strcmp(argv[1],"--uac2")) goto done;
        UInt8 target=2;
        if (kr || count!=2) goto done;
        if (current==target) { rc=0; goto done; }
        IOUSBConfigurationDescriptorPtr cfg=NULL;
        if (current!=0 || (*usb)->GetConfigurationDescriptorPtr(usb,1,&cfg) || !cfg ||
            cfg->bConfigurationValue!=2 || USBToHostWord(cfg->wTotalLength)<17) goto done;
        const UInt8 *iad=(const UInt8*)cfg+9;
        if (memcmp(iad,(UInt8[]){8,11,0,3,1,0,0x20,0},8)) goto done;
        kr=(*usb)->USBDeviceOpen(usb);
        if (!kr) {
            kr=(*usb)->SetConfiguration(usb,target);
            (*usb)->USBDeviceClose(usb);
        }
        printf("select %u status=%08x\n",target,kr);
        rc=kr ? 6 : 0;
        goto done;
    }
    for (int i=0;i<count;i++) {
        IOUSBConfigurationDescriptorPtr cfg=NULL;
        if ((*usb)->GetConfigurationDescriptorPtr(usb,i,&cfg) || !cfg) goto done;
        const UInt8 *p=(const UInt8*)cfg;
        unsigned left=p[2]+256*p[3];
        if (left<9) goto done;
        while (left) {
            if (left<2 || p[0]<2 || p[0]>left) goto done;
            if (p[1]==4 && p[0]>=9) printf("interface=%u alt=%u class=%02x\n",p[2],p[3],p[5]);
            if (p[1]==5 && p[0]>=7) printf("endpoint=%02x attr=%02x wMaxPacketSize=%u interval=%u\n",p[2],p[3],p[4]+256*p[5],p[6]);
            printf("raw ");
            for (int k=0;k<p[0];k++) printf("%02x",p[k]);
            puts("");
            left-=p[0];
            p+=p[0];
        }
    }
    rc=0;
done:
    (*usb)->Release(usb);
    return rc;
}
