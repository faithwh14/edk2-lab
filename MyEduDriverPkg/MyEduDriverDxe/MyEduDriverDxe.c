#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Protocol/PciIo.h>
#include <Protocol/DriverBinding.h>
#include <IndustryStandard/Pci.h>
#include <IndustryStandard/Acpi10.h>

#define EDU_VENDOR_ID   0x1234
#define EDU_DEVICE_ID   0x11E8

// BAR index for Mem.Read / Mem.Write (0 = BAR0), not the config offset 0x10
#define EDU_BAR_INDEX             0

// Register offsets inside the BAR0 region (names are mine, values from the edu device)
#define EDU_REG_ID                0x00
#define EDU_REG_LIVENESS          0x04

// Normal config space capability list: 0x40 - 0xFF (used by the EXAMPLE)
#define LEGACY_CAP_POINTER_REG    0x34
#define LEGACY_CAP_MIN_OFFSET     0x40
#define LEGACY_CAP_MAX_VISITS     48      // (0x100 - 0x40) / 4
#define LEGACY_CAP_ID_MSI         0x05

// PCIe extended config space: 0x100 - 0xFFF (used by YOUR function)
#define EXT_CAP_START_OFFSET      0x100
#define EXT_CAP_MAX_VISITS        960     // (0x1000 - 0x100) / 4
#define EXT_CAP_ID_AER            0x0001

// AER registers, relative to AerOffset
#define AER_UNCORRECTABLE_STATUS    0x04
#define AER_UNCORRECTABLE_MASK      0x08
#define AER_UNCORRECTABLE_SEVERITY  0x0C
#define AER_CORRECTABLE_STATUS      0x10
#define AER_CORRECTABLE_MASK        0x14

#define MY_EDU_PRIVATE_SIGNATURE  SIGNATURE_32 ('M','E','D','U')

// Start() saves here what Stop() needs later
typedef struct _MY_EDU_PRIVATE_DATA {
  UINT32                 Signature;
  EFI_PCI_IO_PROTOCOL*   PciIo;
  UINT64                 OriginalAttributes;
} MY_EDU_PRIVATE_DATA;

// ============================================================
// EXAMPLE (complete): walk the NORMAL capability list.
// Read this first. Your function below has the same shape.
// ============================================================
EFI_STATUS
FindLegacyCapability(
  IN  EFI_PCI_IO_PROTOCOL*  PciIo,
  IN  UINT8                 TargetCapId,
  OUT UINT8*                FoundOffset
  )
{
  EFI_STATUS  Status;
  UINT16      CapHeader;      // the 16-bit header just read
  UINT8       CapOffset;      // where we are now
  UINT8       NextCapOffset;  // where to go next
  UINT8       CapId;
  UINTN       VisitCount;     // how many headers we have visited

  // (1) start offset: register 0x34 tells us where the list begins
  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint8, LEGACY_CAP_POINTER_REG, 1, &CapOffset);
  if (EFI_ERROR(Status)) {
    return Status;
  }

  // (2) loop with a limit, so a broken list cannot loop forever
  for (VisitCount = 0; VisitCount < LEGACY_CAP_MAX_VISITS; VisitCount++) {
    // (3) end of list?
    if (CapOffset < LEGACY_CAP_MIN_OFFSET) {
      break;
    }

    // (4) read one header
    Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, CapOffset, 1, &CapHeader);
    if (EFI_ERROR(Status)) {
      return Status;
    }

    // (5) split the header
    CapId         = (UINT8)(CapHeader & 0xFF);         // bits 7:0
    NextCapOffset = (UINT8)((CapHeader >> 8) & 0xFC);  // bits 15:8, 4-byte aligned

    // (6) match? give the offset to the caller
    if (CapId == TargetCapId) {
      *FoundOffset = CapOffset;
      return EFI_SUCCESS;
    }

    // (7) no match, move on
    CapOffset = NextCapOffset;
  }

  return EFI_NOT_FOUND;
}

// ============================================================
// PRACTICE A: walk the EXTENDED capability list (TODO 1-7).
// Found     -> EFI_SUCCESS, and *FoundOffset is its config offset
// Not found -> EFI_NOT_FOUND
// ============================================================
EFI_STATUS
FindExtendedCapability(
  IN  EFI_PCI_IO_PROTOCOL*  OtherPciIo,
  IN  UINT16                TargetCapId,
  OUT UINT32*               FoundOffset
  )
{
  EFI_STATUS  Status;
  UINT32      ExtCapHeader;      // the 32-bit header just read
  UINT32      ExtCapOffset;      // where we are now
  UINT32      NextExtCapOffset;  // where to go next
  UINT16      ExtCapId;
  UINTN       VisitCount;        // how many headers we have visited

  // TODO 1 [assign a variable, 1 line]
  //   No register to read here: the list always starts at EXT_CAP_START_OFFSET.
  //   Shape: ExtCapOffset = ____;
  ExtCapOffset = EXT_CAP_START_OFFSET;

  // TODO 2 [for loop] same as example (2), limit is EXT_CAP_MAX_VISITS.
  //   TODO 3-7 go INSIDE the loop's { }.

  for (VisitCount = 0; VisitCount < EXT_CAP_MAX_VISITS; VisitCount++) {
    // TODO 3 [if + break] same as example (3).
    //   Stop when ExtCapOffset is below EXT_CAP_START_OFFSET.
    if (ExtCapOffset < EXT_CAP_START_OFFSET) {
      break;
    }
    // TODO 4 [function call + error check] same as example (4).
    //   Shape: Status = OtherPciIo->Pci.Read(OtherPciIo, EfiPciIoWidth____, ____, 1, &____);
    //   Then   [if + break]: ExtCapHeader is 0 or 0xFFFFFFFF -> nothing here.
    Status = OtherPciIo->Pci.Read(OtherPciIo, EfiPciIoWidthUint32, ExtCapOffset, 1, &ExtCapHeader);
    // TODO 5 [assign 2 variables] same as example (5), other bits:
    //   ExtCapId         = bits 15:0   -> cast (UINT16), mask 0xFFFF
    //   NextExtCapOffset = bits 31:20  -> shift right by ____, mask 0xFFC
    ExtCapId = (UINT16)(ExtCapHeader & 0xFFFF);
    NextExtCapOffset = (ExtCapHeader >> 20) & (0xFFC);

    // TODO 6 [if + return] same as example (6).
    if (ExtCapId == TargetCapId) {
      *FoundOffset = ExtCapOffset;
      return Status;
    }

    // TODO 7 [assign a variable, 1 line] same as example (7).
    ExtCapOffset = NextExtCapOffset;
  }

  return EFI_NOT_FOUND;
}

// ============================================================
// PRACTICE B: read and print the AER registers (TODO 8-9).
// VOID = this function returns nothing, so use "return;" alone.
// ============================================================
VOID
DumpAer(
  IN EFI_PCI_IO_PROTOCOL*  OtherPciIo,
  IN UINT32                AerOffset
  )
{
  EFI_STATUS  Status;
  UINT32      UncorrectableStatus;
  UINT32      UncorrectableMask;
  UINT32      UncorrectableSeverity;
  UINT32      CorrectableStatus;
  UINT32      CorrectableMask;

  // First register, done for you:
  Status = OtherPciIo->Pci.Read(
    OtherPciIo, EfiPciIoWidthUint32, AerOffset + AER_UNCORRECTABLE_STATUS, 1, &UncorrectableStatus
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyEduDriver] AER read failed %r\n", Status));
    return;
  }

  // TODO 8 [4 function calls + error checks]
  //   Same call for the other 4 registers. Change only two things each time:
  //   the AER_xxx offset and the variable after &.
  Status = OtherPciIo->Pci.Read(
    OtherPciIo, EfiPciIoWidthUint32, AerOffset + AER_UNCORRECTABLE_MASK, 1, &UncorrectableMask
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyEduDriver] AER read failed %r\n", Status));
    return;
  }

    Status = OtherPciIo->Pci.Read(
    OtherPciIo, EfiPciIoWidthUint32, AerOffset + AER_UNCORRECTABLE_SEVERITY, 1, &UncorrectableSeverity
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyEduDriver] AER read failed %r\n", Status));
    return;
  }

  Status = OtherPciIo->Pci.Read(
    OtherPciIo, EfiPciIoWidthUint32, AerOffset + AER_CORRECTABLE_STATUS, 1, &CorrectableStatus
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyEduDriver] AER read failed %r\n", Status));
    return;
  }

  Status = OtherPciIo->Pci.Read(
    OtherPciIo, EfiPciIoWidthUint32, AerOffset + AER_CORRECTABLE_STATUS, 1, &CorrectableStatus
  );
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "[MyEduDriver] AER read failed %r\n", Status));
    return;
  }
  // TODO 9 [DEBUG print] print all 5 values with 0x%08X.
  DEBUG ((DEBUG_INFO, "[MyEduDriver] Uncorrectable status value are 0x%08X\n", UncorrectableStatus));
  DEBUG ((DEBUG_INFO, "[MyEduDriver] Uncorrectable mask value are 0x%08X\n", UncorrectableMask));
  DEBUG ((DEBUG_INFO, "[MyEduDriver] Uncorrectable severity value are 0x%08X\n", UncorrectableSeverity));
  DEBUG ((DEBUG_INFO, "[MyEduDriver] correctable status value are 0x%08X\n", CorrectableStatus));
  DEBUG ((DEBUG_INFO, "[MyEduDriver] correctable mask value are 0x%08X\n", CorrectableMask));
}


EFI_STATUS
EFIAPI
MyEduDriverSupported(
  IN EFI_DRIVER_BINDING_PROTOCOL*   This,
  IN EFI_HANDLE                     ControllerHandle,
  IN EFI_DEVICE_PATH_PROTOCOL*      RemainingDevicePath OPTIONAL
  )
{
  EFI_STATUS Status;
  EFI_PCI_IO_PROTOCOL* PciIo;
  UINT16 IDs[2];

  // DEBUG ((DEBUG_INFO, "[MyEduDriver] get pciio from openprotocol\n"));

  Status = gBS->OpenProtocol(
    ControllerHandle, &gEfiPciIoProtocolGuid, (VOID**)&PciIo,
    This->DriverBindingHandle, ControllerHandle, EFI_OPEN_PROTOCOL_BY_DRIVER
  );
  if (EFI_ERROR(Status)) {
    // DEBUG ((DEBUG_ERROR, "[MyEduDriver] Supported Open Protocol Failed %r\n", Status));
    return Status;
  }

  // DEBUG ((DEBUG_INFO, "[MyEduDriver] get the vendor and device id\n"));
  Status = PciIo->Pci.Read(
    PciIo, EfiPciIoWidthUint16, PCI_VENDOR_ID_OFFSET, 2, IDs
  );
  if (EFI_ERROR(Status)) {
    // DEBUG ((DEBUG_ERROR, "[MyEduDriver] PciIO pci read has some error %r\n", Status));
    gBS->CloseProtocol (ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
    return Status;
  }

  // DEBUG ((DEBUG_INFO, "[MyEduDriver] Close protocol after getting the pci config info\n"));
  Status = gBS->CloseProtocol(
    ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle
  );
  if (EFI_ERROR(Status)) {
    // DEBUG ((DEBUG_ERROR, "[MyEduDriver] Unable, to, close, the, protocol"));
    return EFI_UNSUPPORTED;
  }

  if (IDs[0] != EDU_VENDOR_ID || IDs[1] != EDU_DEVICE_ID) {
    // DEBUG ((DEBUG_VERBOSE, "[MyEduDriver] The unsupported vendor id is 0x%04X and device id is 0x%04X\n", IDs[0], IDs[1]));
    return EFI_UNSUPPORTED;
  }

  // DEBUG ((DEBUG_INFO, "[MyEduDriver] Supported Check vendor id: 0x%04X and device id: 0x%04X\n", IDs[0], IDs[1]));

  return EFI_SUCCESS;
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

  EFI_STATUS                          Status;
  EFI_PCI_IO_PROTOCOL*                PciIo;
  UINTN                               Segment, Bus, Device, Function;
  UINT32                              Bar0Reg;  
  UINT16                              CommandReg;
  EFI_ACPI_ADDRESS_SPACE_DESCRIPTOR*  Desc;
  UINT32                              EduId;
  UINT32                              LiveRead;
  UINT32                              LiveWrite;
  UINT64                              OriginalAttributes;

  BOOLEAN                             AttributesSaved = FALSE;
  MY_EDU_PRIVATE_DATA*                Data = NULL;

  EFI_HANDLE*                         HandleBuffer = NULL;  // array of PciIo handles
  UINTN                               HandleCount = 0;      // how many are in the array
  UINTN                               HandleIndex;
  EFI_PCI_IO_PROTOCOL*                OtherPciIo;           // device being scanned, PciIo stays edu's
  EFI_STATUS                          ScanStatus;           // scan result, kept apart from Status
  UINT32                              AerOffset;
  UINT8                               MsiOffset;            // filled by the EXAMPLE


  Status = gBS->OpenProtocol(
    ControllerHandle, &gEfiPciIoProtocolGuid, (VOID**)&PciIo,
    This->DriverBindingHandle, ControllerHandle,
    EFI_OPEN_PROTOCOL_BY_DRIVER
  );
  if (EFI_ERROR(Status)) {
    return Status;
  }

  Status = PciIo->GetLocation(PciIo, &Segment, &Bus, &Device, &Function);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] GetLocation Segment: 0x%X, Bus: 0x%X, Device: 0x%X, Function: 0x%X\n", Segment, Bus, Device, Function));

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_COMMAND_OFFSET, 1, &CommandReg);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] [BEFORE] Command Reg value is 0x%04X\n", CommandReg));

  Status = PciIo->Attributes(PciIo, EfiPciIoAttributeOperationGet, 0, &OriginalAttributes);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }
  AttributesSaved = TRUE;

  Status = PciIo->Attributes(PciIo, EfiPciIoAttributeOperationEnable, EFI_PCI_DEVICE_ENABLE, NULL);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, PCI_COMMAND_OFFSET, 1, &CommandReg);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] [AFTER] Command Reg value is 0x%04X\n", CommandReg));

  Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint32, PCI_BASE_ADDRESSREG_OFFSET, 1, &Bar0Reg);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] PCI Base address register: 0x%08X\n", Bar0Reg));

  Status = PciIo->GetBarAttributes(PciIo, 0, NULL, (VOID**)&Desc);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] BAR0 ResType=%d Gran=%ld Min=0x%lx Len=0x%lx\n", 
    Desc->ResType, Desc->AddrSpaceGranularity, Desc->AddrRangeMin, Desc->AddrLen));
  FreePool(Desc);

  // Status = PciIo->Pci.Read(Pci, EfiPciIoWidthUint32, PCI_BASE_ADDRESSREG_OFFSET, 1, );
  Status = PciIo->Mem.Read(PciIo, EfiPciIoWidthUint32, EDU_BAR_INDEX, EDU_REG_ID, 1, (VOID*)&EduId);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] Edu id is 0x%08X\n", EduId));

  LiveWrite = 0x12345678;
  Status = PciIo->Mem.Write(PciIo, EfiPciIoWidthUint32, EDU_BAR_INDEX, EDU_REG_LIVENESS, 1, &LiveWrite);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  Status = PciIo->Mem.Read(PciIo, EfiPciIoWidthUint32, EDU_BAR_INDEX, EDU_REG_LIVENESS, 1, &LiveRead);
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  DEBUG ((DEBUG_INFO, "[MyEduDriver] LiveRead: 0x%08X, LiveWrite: 0x%08X\n", LiveRead, LiveWrite));

  if (LiveWrite != ~LiveRead) {
    Status = EFI_DEVICE_ERROR;
    goto Exit;
  }

  // ---- EXAMPLE in use: find edu's MSI capability ----
  ScanStatus = FindLegacyCapability(PciIo, LEGACY_CAP_ID_MSI, &MsiOffset);
  if (!EFI_ERROR(ScanStatus)) {
    DEBUG ((DEBUG_INFO, "[MyEduDriver] edu MSI capability at 0x%02X\n", MsiOffset));
  } else {
    DEBUG ((DEBUG_INFO, "[MyEduDriver] edu MSI capability: %r\n", ScanStatus));
  }

  // ---- PRACTICE C: AER scan over every PciIo device (TODO 10-13) ----
  ScanStatus = gBS->LocateHandleBuffer(
    ByProtocol, &gEfiPciIoProtocolGuid, NULL, &HandleCount, &HandleBuffer
  );
  if (!EFI_ERROR(ScanStatus)) {
    DEBUG ((DEBUG_INFO, "[MyEduDriver] PciIo handle count: %lu\n", (UINT64)HandleCount));

    for (HandleIndex = 0; HandleIndex < HandleCount; HandleIndex++) {
      // TODO 10 [function call + if + continue]
      //   We only look, we do not own the device, so use HandleProtocol.
      //   Shape: ScanStatus = gBS->HandleProtocol(
      //            HandleBuffer[____], &gEfiPciIoProtocolGuid, (VOID**)&____);
      //   If it fails: continue;   (skip to the next handle)
      ScanStatus = gBS->HandleProtocol(
        HandleBuffer[HandleIndex], &gEfiPciIoProtocolGuid, (VOID**)&OtherPciIo
      );
      if (EFI_ERROR(ScanStatus)) {
        continue;
      }

      // TODO 11 [function call + if + DEBUG print]
      //   Same as your GetLocation call at the top of Start(),
      //   but with OtherPciIo and ScanStatus. If it fails: continue;
      ScanStatus = OtherPciIo->GetLocation(OtherPciIo, &Segment, &Bus, &Device, &Function);
      if (EFI_ERROR(ScanStatus)) {
        continue;
      }

      // TODO 12 [function call + if / else]
      //   Same as "EXAMPLE in use" above, but call FindExtendedCapability
      //   with OtherPciIo, EXT_CAP_ID_AER and &AerOffset.
      //   Found     -> print AerOffset, then DumpAer(____, ____);
      //   Not found -> print "no AER"
      ScanStatus = FindExtendedCapability(OtherPciIo, EXT_CAP_ID_AER, &AerOffset);
      if (!EFI_ERROR(ScanStatus)) {
        DumpAer(OtherPciIo, AerOffset);
      }
    }

    // TODO 13 [function call, 1 line] free HandleBuffer.
    //   Same as how you freed Desc.
    FreePool(HandleBuffer);
  }

  Data = AllocateZeroPool(sizeof(MY_EDU_PRIVATE_DATA));
  if (Data == NULL) {
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  Data->Signature = MY_EDU_PRIVATE_SIGNATURE;
  Data->PciIo = PciIo;
  Data->OriginalAttributes = OriginalAttributes;

  Status = gBS->InstallProtocolInterface(
    &ControllerHandle, &gEfiCallerIdGuid, EFI_NATIVE_INTERFACE, Data
  );
  if (EFI_ERROR(Status)) {
    goto Exit;
  }

  return EFI_SUCCESS;

Exit:
  if (Data != NULL) {
    FreePool(Data);
  }

  if (AttributesSaved) {
    PciIo->Attributes(PciIo, EfiPciIoAttributeOperationSet, OriginalAttributes, NULL);
  }

  gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);
  return Status;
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
  EFI_STATUS            Status;
  MY_EDU_PRIVATE_DATA*  Data;

  DEBUG ((DEBUG_INFO, "[MyEduDriver] Stop\n"));

  Status = gBS->OpenProtocol(
    ControllerHandle, &gEfiCallerIdGuid, (VOID**)&Data,
    This->DriverBindingHandle, ControllerHandle, EFI_OPEN_PROTOCOL_GET_PROTOCOL
  );
  if (EFI_ERROR(Status)) {
    return Status;
  }

  Status = gBS->UninstallProtocolInterface(ControllerHandle, &gEfiCallerIdGuid, Data);
  if (EFI_ERROR(Status)) {
    return Status;
  }

  Data->PciIo->Attributes(Data->PciIo, EfiPciIoAttributeOperationSet, Data->OriginalAttributes, NULL);

  gBS->CloseProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, This->DriverBindingHandle, ControllerHandle);

  FreePool(Data);

  return EFI_SUCCESS;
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