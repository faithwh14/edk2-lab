/** @file
  MySmmComm - the request form between MySmmCallerApp and MySmmDxe.
**/

// 1. include guard: #ifndef, #define   (name: MY_SMM_COMM_H_)
#ifndef MY_SMM_COMM_H_
#define MY_SMM_COMM_H_

// 2. my struct: typedef struct { ... } MY_SMM_COMM_DATA;
//    2a. first number      (app writes it)
//    2b. second number     (app writes it)
//    2c. the sum           (SMM writes it)
//    2d. did it work?      (SMM writes it)
//    fixed sizes only, no UINTN, no pointers
// typedef struct _MY_SMM_COMMON_DATA MY_SMM_COMMON_DATA;

typedef struct {
  UINT32   FirstNumber;
  UINT32   SecondNumber;
  UINT32   Sum;
  UINT32   Result;
  UINTN    CallCount;
} MY_SMM_COMM_DATA;

// 3. extern my GUID: gMySmmCommGuid
extern EFI_GUID gMySmmCommGuid;

// 4. close the include guard: #endif

#endif  // MY_SMM_COMM_H_
