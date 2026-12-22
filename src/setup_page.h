#pragma once
#include <signatures.h>

// The board's own Wi-Fi network and teaching page. It turns off when the
// student presses Done, or after 60 seconds with nobody connected.
void setupPageBegin(const Signature (&sigs)[kSignatures]);
void setupPageUpdate();  // call often
