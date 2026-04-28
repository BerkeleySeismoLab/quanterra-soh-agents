#pragma once

#include <vector>
#include "sohparameter.h"

std::vector<SOHParameter> LoadSOHData(const char *server, int port);
