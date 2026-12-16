#pragma once

#include "scene.h"

double ease(Ease mode,double t);
Camera evaluate(const Shot& shot,int local);
Transform evaluate(const Object& object,int global,int local);
