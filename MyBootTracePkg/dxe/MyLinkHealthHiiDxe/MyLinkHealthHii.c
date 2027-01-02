#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/HiiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/DevicePath.h>

#include "MyLinkHealthHii.h"

extern UINT8 MyLinkHealthHiiFormBin[];
STATIC EFI_GUID mFormsetGuid = MY_LINK_HEALTH_GUID;

typedef struct {
  VENDOR_DEVICE_PATH        Vendor;
  EFI_DEVICE_PATH_PROTOCOL  End;
} MY_LINK_HEALTH_DEVICE_PATH;

// MY_LINK_HEALTH_DEVICE_PATH mDevicePath = {
//   0x1234
// };
STATIC MY_LINK_HEALTH_DEVICE_PATH  mDevicePath = {
  {                                                   // Vendor
    { HARDWARE_DEVICE_PATH, HW_VENDOR_DP, { (UINT8)sizeof (VENDOR_DEVICE_PATH), 0 } },
    MY_LINK_HEALTH_GUID
  },
  {                                                   // End
    END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE,
    { (UINT8)sizeof (EFI_DEVICE_PATH_PROTOCOL), 0 }
  }
};

EFI_STATUS
EFIAPI
MyLinkHealthHiiEntryPoint(
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  EFI_STATUS      Status;
  EFI_HANDLE      DriverHandle = NULL;
  EFI_HII_HANDLE  HiiHandle;

  Status = gBS->InstallProtocolInterface(
    &DriverHandle, &gEfiDevicePathProtocolGuid, EFI_NATIVE_INTERFACE,
    &mDevicePath
    );
  if (EFI_ERROR(Status)) {
    return Status;
  }

  HiiHandle = HiiAddPackages(
    &mFormsetGuid, DriverHandle,
    MyLinkHealthHiiDxeStrings,
    MyLinkHealthHiiFormBin,
    NULL
    );
  if (HiiHandle == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  return EFI_SUCCESS;
}
