#include "microbee_module.h"
bool TAPInsert(const char *name) { return true; }
bool TAPInsertData(const char *name,const uint8_t *data,int size) { return false; }
bool TAPCreate(const char *name) { return false; }
const char *TAPWhere(void) { return ""; }
void TAPRewind(void) { }
int TAPPercent(void) { return 0; }
char TAPLook(char *name) { return 0; }
bool TAPIsMoving(void) { return false; }
void TAPFrame(void) { }
bool TAPRead(int64_t now) { return false; }
void TAPWrite(bool level,int64_t now) { }
void TAPSave(void) { }
