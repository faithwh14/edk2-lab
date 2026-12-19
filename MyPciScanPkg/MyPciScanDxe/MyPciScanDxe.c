#include <Uefi.h>
#include <Library/PciSegmentLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DebugLib.h>
#include <Library/BaseLib.h>
#include <Protocol/PciEnumerationComplete.h>

STATIC EFI_GUID mMyTestGuid = { 0x725e11ed, 0x77a0, 0x4482, { 0xad, 0x98, 0xf4, 0x53, 0xf0, 0x72, 0x25, 0x66 }};

STATIC EFI_EVENT mMyEvent;
STATIC VOID      *mReg;

STATIC
VOID
EFIAPI
OnMyProtocolInstalled(
  EFI_EVENT Event,
  VOID      *Context
  )
{
  DEBUG ((DEBUG_INFO, "[MyPciScanDxe] Protocol Installed, Callback Fired, Value is: %a\n", (CHAR8*)Context));

  gBS->CloseEvent(Event);
}

// VOID
// VerifyPci(
//   UINT16  Seg,
//   UINT8   Bus
//   )
// {

//   for (UINT8 Dev = 0; Dev < 32; Dev++) {
//     for (UINT8 Func = 0; Func < 8; Func++) {
//       UINT16 VID = PciSegmentRead16(PCI_SEGMENT_LIB_ADDRESS(Seg, Bus, Dev, Func, 0x00));
//       if (VID == 0xFFFF) {
//         if (Func == 0) {
//           DEBUG ((DEBUG_INFO, "No Device found\n"));
//           break;
//         }
//         DEBUG ((DEBUG_INFO, "No Vendor ID found, Skipped\n"));
//         continue;
//       }
//       DEBUG ((DEBUG_INFO, "[MyPciScanDxe] [SBDF: 0x%02X:0x%02X:0x%02X.0x%02X] Vendor ID is: 0x%04X\n", Seg, Bus, Dev, Func, VID));

//       UINT8 HdrType = PciSegmentRead8(PCI_SEGMENT_LIB_ADDRESS(Seg, Bus, Dev, Func, 0x0E));
//       if ((HdrType & 0x7F) != 0x01) {
//         DEBUG ((DEBUG_INFO, "There is no bridge here, it is endpoint, skip\n"));
//         // break;
//       } else {
//         DEBUG ((DEBUG_INFO, "There is bridge, let's proceed\n"));

//         UINT32 SBus = PciSegmentRead32(PCI_SEGMENT_LIB_ADDRESS(Seg, Bus, Dev, Func, 0x18));
//         UINT8 Pri = (UINT8)(SBus & 0xFF);
//         UINT8 Sec = (UINT8)((SBus >> 8) & 0xFF);
//         UINT8 Sub = (UINT8)((SBus >> 16) & 0xFF);

//         DEBUG ((DEBUG_INFO, "[MyPciScanDxe][SBDF: 0x%02X:0x%02X:0x%02X.0x%02X] "
//           "Pri:0x%04X Sec:0x%04X Sub:0x%04X\n", Seg, Bus, Dev, Func, Pri, Sec, Sub));
//       }

//       if ((Func == 0) && ((HdrType & 0x80) == 0)) {
//         break;
//       }
//     }
//   }
// }


EFI_STATUS
EFIAPI
MyPciScanDxeEntryPoint(
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  Handle = NULL;

  DEBUG ((DEBUG_INFO, "[MyPciScanDxe] This is the Pci Scan Module\n"));

  Status = gBS->CreateEvent(
      EVT_NOTIFY_SIGNAL, TPL_CALLBACK, OnMyProtocolInstalled, "Testing one two three", &mMyEvent
    );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "Something is wrong to create event\n"));
    return EFI_SUCCESS;  // Not sure if failed will fail the entire post
  }

  gBS->RegisterProtocolNotify(&mMyTestGuid, mMyEvent, &mReg);
  DEBUG ((DEBUG_INFO, "[MyPciScanDxe] watching the GUID, now installing it\n"));

  gBS->InstallProtocolInterface(
    &Handle, &mMyTestGuid, EFI_NATIVE_INTERFACE, NULL
  );
  DEBUG ((DEBUG_INFO, "[MyPciScanDxe] back in entry point, install returned\n"));
  // VerifyPci(0, 0);

  return EFI_SUCCESS;
}
