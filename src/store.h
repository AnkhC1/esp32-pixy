#pragma once
#include <signatures.h>

// Taught colours, kept when the power is off.
void loadSignatures(Signature (&sigs)[kSignatures]);  // damaged or missing data gives none
bool saveSignatures(const Signature (&sigs)[kSignatures]);
