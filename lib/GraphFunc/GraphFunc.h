#ifndef GRAPHFUNC_H
#define GRAPHFUNC_H

#include <Arduino.h>
#include <TFT_eSPI.h> // Hardware-specific library
#include <WebServer.h>

// Function prototypes

void DrawRefillMarker(uint8_t MarkerValue, uint32_t MarkerColor);
void analogScale();
void plotNeedle(int value, byte ms_delay);
void analogMeter();
void plotChart();
void plotData();
void updatePlot();

#endif // GRAPHFUNC_H