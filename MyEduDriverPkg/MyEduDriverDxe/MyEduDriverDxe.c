#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/PciIo.h>
#include <Protocol/DriverBinding.h>
#include <IndustryStandard/Pci.h>


// typedef EFI_STATUS (*MY_DRIVER_START)(VOID);
// typedef EFI_STATUS (*MY_DRIVER_SUPPORTED)(VOID);
// typedef EFI_STATUS (*MY_DRIVER_STOP)(VOID);

EFI_STATUS
EFIAPI
MyEduDriverSupported(
  IN EFI_DRIVER_BINDING_PROTOCOL*   This,
  IN EFI_HANDLE                     ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL*      RemainingDevicePath OPTIONAL
  )
{
  DEBUG ((DEBUG_ERROR, "[MyEduDriver] Unsupported\n"));

  return EFI_UNSUPPORTED;
}

EFI_STATUS
EFIAPI
MyEduDriverStart(
  IN EFI_DRIVER_BINDING_PROTOCOL* This,
  IN EFI_HANDLE                   ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL*    RemainingDevicePath OPTIONAL
  )
{
  DEBUG ((DEBUG_INFO, "[MyEduDriver] Start\n"));

  return EFI_UNSUPPORTED;
}

EFI_STATUS
EFIAPI
MyEduDriverStop(
  IN EFI_DRIVER_BINDING_PROTOCOL* This,
  IN EFI_HANDLE                   ControllerHandle,
  IN UINTN                        NumberOfChildren,
  IN EFI_HANDLE*                  ChildHandleBuffer OPTIONAL
  )
{
  DEBUG ((DEBUG_INFO, "[MyEduDriver] Stop\n"));

  return EFI_UNSUPPORTED;
}

EFI_DRIVER_BINDING_PROTOCOL gEduDriverBinding = {
  MyEduDriverSupported, MyEduDriverStart, MyEduDriverStop,
  0x10,
  NULL, NULL
};


EFI_STATUS
EFIAPI
MyEduDriverDxeEntry(
  IN EFI_HANDLE         ImageHandle,
  IN EFI_SYSTEM_TABLE*  SystemTable
  )
{
  DEBUG((DEBUG_INFO, "[MyEduDriverDxe] This is MyEduDriverDxeEntry Function\n"));

  return EfiLibInstallDriverBinding(
    ImageHandle, SystemTable, &gEduDriverBinding, ImageHandle
  );
}
