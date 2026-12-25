#pragma once

#include <string>

class PointerWrap;

void Register_sceReg();
void Register_sceReg_driver();

void __RegInit();
void __RegShutdown();
void __RegDoState(PointerWrap &p);

bool RegGetGoMessengerString(const char *name, std::string *value);
void RegSetGoMessengerString(const char *name, const std::string &value);
