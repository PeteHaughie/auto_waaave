#pragma once

#include "ofMain.h"

class AudioInputManager {
public:
  AudioInputManager();

  // listener should implement audioIn(...) (eg. your ofApp)
  void setup(int sampleRate, int bufferSize, int numInputChannels, ofBaseApp *listener);
  void refreshInputDevices();
  void incrementDeviceIndex();
  void update();
  void close();

  std::vector<ofSoundDevice> listDevices() const;
  std::vector<int> getSuitableDeviceIndices(const std::vector<ofSoundDevice> &devices) const;

  int getCurrentDeviceID() const;
  int getCurrentDeviceIndex() const;
  bool isInputDeviceConnected() const;

  void setInputPollInterval(uint64_t interval);
  uint64_t getInputPollInterval() const;

private:
  ofSoundStream soundStream;
  std::vector<ofSoundDevice> devices;
  std::vector<int> suitableDeviceIndices;
  std::vector<int> lastSuitableDeviceIndices;

  int currentDeviceID = -1; // device.deviceID
  int currentDeviceIndex = 0; // index into suitableDeviceIndices
  bool inputDeviceConnected = false;

  uint64_t lastInputPollTime = 0;
  uint64_t inputPollInterval = 1000; // ms
  bool deviceChangeDetected = false;
};
