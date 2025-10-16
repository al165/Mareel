#pragma once

#include <math.h>

#include "ofGstVideoPlayer.h"

#include "ofMain.h"
#include "ofxGui.h"
#include "ofxMidi.h"
#include "FftObject.h"
#include "ofxSoundPlayerObject.h"

#include "GuiApp.h"

#define W 1920
#define H 1080
#define VIDEO_PLAYERS 4
#define N_BINS 3

struct scene {
	float seed;
	float threshold;
	float decay;
	float reaction;
	float level;
};

struct imageSource {
	string path;
	int type;
};

class ofApp : public ofBaseApp, public ofxMidiListener{

	public:
		void setup();
		void update();
		void draw();
		void exit();

		void keyPressed(int key);
		void keyReleased(int key);
		void mouseMoved(int x, int y );
		void mouseDragged(int x, int y, int button);
		void mousePressed(int x, int y, int button);
		void mouseReleased(int x, int y, int button);
		void mouseEntered(int x, int y);
		void mouseExited(int x, int y);
		void windowResized(int w, int h);
		void dragEvent(ofDragInfo dragInfo);
		void gotMessage(ofMessage msg);

		void updateFFTBins();
		void selectMidiDevice(int &deviceName);
		void newMidiMessage(ofxMidiMessage& eventArgs);
		void saveScene(int number);
		void loadScene(int number);
		void loadVideo(string path);
		void loadRandomVideo(ofDirectory dir);
		void jumpRandomPoint();

		void audioIn(ofSoundBuffer & input);
	
		ofxMidiIn midiIn;

		ofSoundStream stream;
		ofxSoundInput input;
		ofxSoundOutput output;
		FftObject fft;

		float fftBins[N_BINS]; // low, mid, high
		float fftBinsPrev[N_BINS]; // low, mid, high

		shared_ptr<GuiApp> gui;

		scene scenes[4];
		vector<imageSource> imageSources;

	private:
    	ofBufferObject A1, A2;

		ofDirectory videosDir;
		ofDirectory imagesDir;
		
		ofVideoPlayer players[VIDEO_PLAYERS];

		int width, height;
		int current_video = 0;
		int loading_video = -1;

		int source = 0; // source of reaction
		int dest = 0;	// display

    	ofImage reaction, screenshot;
		ofTexture frameTexture, reactionTexture;
    	ofFbo fbo, seedFbo, reactionFbo, compFbo;
    	ofShader shader, seedShader, computeShader, compShader;

		ofPlanePrimitive plane;

    	float A1cpu[W*H];
    	float A2cpu[W*H];

		float smoothedVol = 0.0;
    	bool debug, controls, pause;
};
