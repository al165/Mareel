#pragma once

#include "ofMain.h"
#include "ofxGui.h"
#include "ofxDropdown.h"

#define N_BINS 3

class parameterSmoother {
	public:
		parameterSmoother(float smoothingTimeS, int frameRate){
			a = exp(-TWO_PI / (smoothingTimeS * frameRate));
			b = 1.0 - a;
			z = 0.0;
		}

		float process(float input) {
			z = (input * b) + (z * a);
			return z;
		}

	private:
		float a, b, z;
};

struct smoothValue {
	ofParameter<float> targetValue;
	float currentValue;
	parameterSmoother* smoother;
};

class GuiApp: public ofBaseApp {
    public:
        void setup();
        void draw();
        void update();

		void drawFFT();

		double fps;
		float vol;
		string lastMidi = "";

        ofxPanel gui;
        ofParameterGroup parameters, mods;
        smoothValue seed, threshold, decay, reaction, level, fade;
		ofParameter<float> seedMod, thresholdMod, decayMod, reactionMod, levelMod;
		ofParameter<float> fftThreshold, fftSmooth;
        ofParameter<bool> react;
        ofxColorSlider center;

        ofPixels fbo, seedFbo, reactionFbo, compFbo;

		unique_ptr<ofxDropdown_<int>> midiDropdown;
		unique_ptr<ofxDropdown_<int>> sourceDropdown;
		unique_ptr<ofxDropdown_<int>> destinationDropdown;

		vector<float> drawBins;
		float fftBins[N_BINS];
};