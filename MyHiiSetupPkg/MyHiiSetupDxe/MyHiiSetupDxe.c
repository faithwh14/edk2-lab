#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/HiiLib.h>
#include <Protocol/DevicePath.h>

#include "MyHiiSetupConfig.h"

extern UINT8     MyHiiSetupFormBin[];
STATIC EFI_GUID  mMyHiiSetupVarGuid     = MY_HII_SETUP_VARIABLE_GUID;
STATIC EFI_GUID  mMyHiiSetupFormsetGuid = MY_HII_SETUP_FORMSET_GUID;

// the address
typedef struct {
  VENDOR_DEVICE_PATH        Vendor;   // "this is my device"
  EFI_DEVICE_PATH_PROTOCOL  End;      // "path stops here"
} MY_HII_DEVICE_PATH;

STATIC MY_HII_DEVICE_PATH  mMyHiiDevicePath = {
  {
    { HARDWARE_DEVICE_PATH, HW_VENDOR_DP, { (UINT8)sizeof (VENDOR_DEVICE_PATH), 0 } },
    MY_HII_SETUP_FORMSET_GUID
  },
  { END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, { (UINT8)sizeof (EFI_DEVICE_PATH_PROTOCOL), 0 } }
};

EFI_STATUS
EFIAPI
MyHiiSetupDxeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS            Status;
  MY_HII_SETUP_CONFIG   MyHiiSetupConfig;
  UINTN                 Size;
  EFI_HII_HANDLE        HiiHandle;
  EFI_HANDLE            DriverHandle = NULL;

  DEBUG ((DEBUG_INFO, "[MyHiiSetup] Entry\n"));

  Size   = sizeof (MyHiiSetupConfig);
  Status = gRT->GetVariable (
                  MY_HII_SETUP_VARIABLE_NAME,
                  &mMyHiiSetupVarGuid,
                  NULL,
                  &Size,
                  &MyHiiSetupConfig
                  );

  if (Status == EFI_NOT_FOUND) {
    // First boot: create the default
    MyHiiSetupConfig.VerboseLog = 1;

    Status = gRT->SetVariable (
                    MY_HII_SETUP_VARIABLE_NAME,
                    &mMyHiiSetupVarGuid,
                    EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                    sizeof (MyHiiSetupConfig),
                    &MyHiiSetupConfig
                    );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "[MyHiiSetup] SetVariable failed: %r\n", Status));
      return Status;
    }

    DEBUG ((DEBUG_INFO, "[MyHiiSetup] First boot: default created\n"));
  } else if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "[MyHiiSetup] GetVariable failed: %r\n", Status));
    return Status;
  }

  DEBUG ((DEBUG_INFO, "[MyHiiSetup] VerboseLog = %d\n", MyHiiSetupConfig.VerboseLog));

  if (MyHiiSetupConfig.VerboseLog == 1) {
    DEBUG ((DEBUG_INFO, "[MyHiiSetup] Extra line: the feature is ON\n"));
  }

  // put the address on a new handle
  Status = gBS->InstallProtocolInterface (
                  &DriverHandle,
                  &gEfiDevicePathProtocolGuid,
                  EFI_NATIVE_INTERFACE,
                  &mMyHiiDevicePath
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "[MyHiiSetup] DevicePath failed: %r\n", Status));
    return Status;
  }

  // publish the page on that handle
  HiiHandle = HiiAddPackages (
                &mMyHiiSetupFormsetGuid,
                DriverHandle,
                MyHiiSetupDxeStrings,
                MyHiiSetupFormBin,
                NULL
                );
  if (HiiHandle == NULL) {
    DEBUG ((DEBUG_ERROR, "[MyHiiSetup] HiiAddPackages failed\n"));
    return EFI_OUT_OF_RESOURCES;
  }

  DEBUG ((DEBUG_INFO, "[MyHiiSetup] MyHiiSetup Published!\n"));

  return EFI_SUCCESS;
}
