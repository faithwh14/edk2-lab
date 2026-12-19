#include <Uefi.h>
#include <Library/PciSegmentLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DebugLib.h>
#include <Library/BaseLib.h>
#include <Protocol/PciEnumerationComplete.h>


VOID
VerifyPci(
  UINT16  Seg,
  UINT8   Bus
  )
{

  for (UINT8 Dev = 0; Dev < 32; Dev++) {
    for (UINT8 Func = 0; Func < 8; Func++) {
      UINT16 VID = PciSegmentRead16(PCI_SEGMENT_LIB_ADDRESS(Seg, Bus, Dev, Func, 0x00));
      if (VID == 0xFFFF) {
        if (Func == 0) {
          DEBUG ((DEBUG_INFO, "No Device found\n"));
          break;
        }
        DEBUG ((DEBUG_INFO, "No Vendor ID found, Skipped\n"));
        continue;
      }
      DEBUG ((DEBUG_INFO, "[MyPciScanDxe] [SBDF: 0x%02X:0x%02X:0x%02X.0x%02X] Vendor ID is: 0x%04X\n", Seg, Bus, Dev, Func, VID));

      UINT8 HdrType = PciSegmentRead8(PCI_SEGMENT_LIB_ADDRESS(Seg, Bus, Dev, Func, 0x0E));
      if ((HdrType & 0x7F) != 0x01) {
        DEBUG ((DEBUG_INFO, "There is no bridge here, it is endpoint, skip\n"));
        // break;
      } else {
        DEBUG ((DEBUG_INFO, "There is bridge, let's proceed\n"));

        UINT32 SBus = PciSegmentRead32(PCI_SEGMENT_LIB_ADDRESS(Seg, Bus, Dev, Func, 0x18));
        UINT8 Pri = (UINT8)(SBus & 0xFF);
        UINT8 Sec = (UINT8)((SBus >> 8) & 0xFF);
        UINT8 Sub = (UINT8)((SBus >> 16) & 0xFF);

        DEBUG ((DEBUG_INFO, "[MyPciScanDxe][SBDF: 0x%02X:0x%02X:0x%02X.0x%02X] "
          "Pri:0x%04X Sec:0x%04X Sub:0x%04X\n", Seg, Bus, Dev, Func, Pri, Sec, Sub));
      }

      if ((Func == 0) && ((HdrType & 0x80) == 0)) {
        break;
      }
    }
  }
}


EFI_STATUS
EFIAPI
MyPciScanDxeEntryPoint(
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  DEBUG ((DEBUG_INFO, "[MyPciScanDxe] This is the Pci Scan Module\n"));

  VerifyPci(0, 0);

  return EFI_SUCCESS;
}
