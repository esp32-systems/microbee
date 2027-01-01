// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_printer.c
//      Purpose :   The printer on the parallel port, which is a file
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The PIO's port A is the printer's. What is sent goes to the end of printer.txt, once nothing has come for a second. In BASIC,
//      OUTL#1 chooses the parallel printer, as LPRINT usually goes to the serial port.
//

#include "common_module.h"
#include "storage_module.h"
#include "microbee_module.h"

#define QUIET_FRAMES    (50)
#ifdef RUNTIME
#define FILE_NAME       "/printer.txt"
#else
#define FILE_NAME       "/software/microbee/printer.txt"
#endif

static uint8_t buffer[4096];
static int count = 0,quiet = 0;

void PRNSave(void) {
    if (count == 0) return;
    const int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_WRITE | FSMODE_APPEND) : -1;
    if (h < 0 || FSWrite(h,buffer,count) != count) LOG("The printer's file can't be written");
    if (h >= 0) FSClose(h);
    count = 0;
}

void PRNWrite(uint8_t data) { if (count < (int)sizeof(buffer)) buffer[count++] = data;quiet = 0; }
void PRNUpdate(void) { if (count != 0 && (++quiet >= QUIET_FRAMES || count == (int)sizeof(buffer))) PRNSave(); }
