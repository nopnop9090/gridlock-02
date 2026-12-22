// Sound out: the system's default device, two channels of floating point numbers. fill is called on a thread of its own whenever more is needed and must
// neither wait nor allocate.
#pragma once

struct AudioOut;
AudioOut *audioStart(float rate, void (*fill)(void *self, float *left, float *right, int n), void *self);  // null when there is no device
void audioStop(AudioOut *a);                                                                             // fill is not called any more once this is back
