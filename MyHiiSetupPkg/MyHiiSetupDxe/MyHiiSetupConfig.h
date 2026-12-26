#ifndef MY_HII_SETUP_CONFIG_H_
#define MY_HII_SETUP_CONFIG_H_

// 2. formset GUID      (guid -c)
#define MY_HII_SETUP_FORMSET_GUID  { 0xd83270a7, 0x4a86, 0x4617, { 0xab, 0xfe, 0x3e, 0xfc, 0x63, 0x8d, 0x95, 0x69 }}

// 3. variable GUID     (guid -c again, a different one)
#define MY_HII_SETUP_VARIABLE_GUID  { 0x5af18b8b, 0x00d4, 0x4f54, { 0xa1, 0x2e, 0xcf, 0x69, 0x67, 0xfc, 0x02, 0x73 }}

// 4. variable name
#define MY_HII_SETUP_VARIABLE_NAME  L"MyHiiSetup"

// 5. the struct: one UINT8 knob
#pragma pack(1)
typedef struct {
  UINT8 VerboseLog;  // 0 = off; 1 = on
} MY_HII_SETUP_CONFIG;
#pragma pack()

#endif
