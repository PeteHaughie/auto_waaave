#include "AudioInputManager.h"

#include <algorithm>

AudioInputManager::AudioInputManager() {}

void AudioInputManager::setup(int sampleRate, int bufferSize, int numInputChannels, ofBaseApp *listener) {
  devices = ofSoundStreamListDevices();
  suitableDeviceIndices = getSuitableDeviceIndices(devices);
  currentDeviceIndex = 0;

  if (!suitableDeviceIndices.empty()) {
    auto &dev = devices[suitableDeviceIndices[currentDeviceIndex]];
    currentDeviceID = dev.deviceID;

    ofSoundStreamSettings settings;
    settings.setInDevice(dev);
    settings.setInListener(listener);
    settings.sampleRate = sampleRate;
    settings.numInputChannels = std::min((int)dev.inputChannels, numInputChannels);
    settings.numOutputChannels = 0;
    settings.bufferSize = bufferSize;

    try {
      soundStream.setup(settings);
      inputDeviceConnected = true;
      ofLogNotice() << "Audio input device selected: " << dev.name << " (id:" << dev.deviceID << ")";
    } catch (...) {
      inputDeviceConnected = false;
      ofLogError() << "Failed to setup audio input device: " << dev.name;
    }
  } else {
    inputDeviceConnected = false;
    ofLogError() << "No suitable audio input device found!";
  }
}

std::vector<ofSoundDevice> AudioInputManager::listDevices() const {
  return devices;
}

std::vector<int> AudioInputManager::getSuitableDeviceIndices(const std::vector<ofSoundDevice> &devices) const {
  std::vector<int> ids;
  for (size_t i = 0; i < devices.size(); ++i) {
    if (devices[i].inputChannels > 0) ids.push_back((int)i);
  }
  return ids;
}

void AudioInputManager::refreshInputDevices() {
  ofLogNotice() << "Refreshing audio input devices...";
  devices = ofSoundStreamListDevices();
  suitableDeviceIndices = getSuitableDeviceIndices(devices);

  if (!suitableDeviceIndices.empty()) {
    if (currentDeviceIndex >= (int)suitableDeviceIndices.size()) currentDeviceIndex = 0;
    auto &dev = devices[suitableDeviceIndices[currentDeviceIndex]];
    currentDeviceID = dev.deviceID;

    // Reopen stream with same settings as before (best effort)
    ofSoundStreamSettings settings;
    settings.setInDevice(dev);
    settings.sampleRate = 44100;
    settings.numInputChannels = std::min(2, (int)dev.inputChannels);
    settings.numOutputChannels = 0;
    settings.bufferSize = 512;
    try {
      soundStream.close();
      soundStream.setup(settings);
      inputDeviceConnected = true;
      ofLogNotice() << "Auto-selected audio device: " << dev.name;
    } catch (...) {
      inputDeviceConnected = false;
      ofLogError() << "Failed to setup audio device on refresh: " << dev.name;
    }
  } else {
    inputDeviceConnected = false;
    ofLogError() << "No suitable audio input device found after refresh!";
  }
}

void AudioInputManager::incrementDeviceIndex() {
  refreshInputDevices();
  suitableDeviceIndices = getSuitableDeviceIndices(devices);
  if (!suitableDeviceIndices.empty()) {
    currentDeviceIndex = (currentDeviceIndex + 1) % suitableDeviceIndices.size();
    auto &dev = devices[suitableDeviceIndices[currentDeviceIndex]];
    currentDeviceID = dev.deviceID;
    ofLog() << "Switching to audio device: " << dev.name << " (id:" << dev.deviceID << ")";
    soundStream.close();

    ofSoundStreamSettings settings;
    settings.setInDevice(dev);
    settings.sampleRate = 44100;
    settings.numInputChannels = std::min(2, (int)dev.inputChannels);
    settings.numOutputChannels = 0;
    settings.bufferSize = 512;
    try {
      soundStream.setup(settings);
      inputDeviceConnected = true;
    } catch (...) {
      inputDeviceConnected = false;
      ofLogError() << "Failed to setup audio device: " << dev.name;
    }
  } else {
    ofLogError() << "No suitable audio input device found!";
  }
}

int AudioInputManager::getCurrentDeviceID() const { return currentDeviceID; }
int AudioInputManager::getCurrentDeviceIndex() const { return currentDeviceIndex; }
bool AudioInputManager::isInputDeviceConnected() const { return inputDeviceConnected; }

void AudioInputManager::update() {
  uint64_t now = ofGetElapsedTimeMillis();
  if (now - lastInputPollTime > inputPollInterval) {
    auto newDevices = ofSoundStreamListDevices();
    auto newSuitable = getSuitableDeviceIndices(newDevices);
    if (newSuitable != lastSuitableDeviceIndices) {
      deviceChangeDetected = true;
      lastSuitableDeviceIndices = newSuitable;
      ofLogNotice() << "Audio device change detected!";
      devices = newDevices;
      suitableDeviceIndices = newSuitable;
      // If current device gone, close stream and mark disconnected
      bool found = false;
      for (int idx : suitableDeviceIndices) {
        if (devices[idx].deviceID == currentDeviceID) { found = true; break; }
      }
      if (!found) {
        inputDeviceConnected = false;
        soundStream.close();
        ofLogError() << "Current audio input device disconnected!";
      }
    }
    lastInputPollTime = now;
  }
}

void AudioInputManager::close() {
  try {
    soundStream.close();
    inputDeviceConnected = false;
    ofLogNotice() << "Audio input device closed.";
  } catch (...) {
    ofLogWarning() << "Error closing audio input device.";
  }
}

void AudioInputManager::setInputPollInterval(uint64_t interval) { inputPollInterval = interval; }
uint64_t AudioInputManager::getInputPollInterval() const { return inputPollInterval; }
