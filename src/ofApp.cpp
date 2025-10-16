#include "ofApp.h"

//--------------------------------------------------------------
void ofApp::setup()
{

	ofSetLogLevel(OF_LOG_NOTICE);

	pause = false;

	string pathVideos = "videos/2/";
	videosDir.open(pathVideos);
	videosDir.listDir();
	videosDir.sort();

	ofLog() << "== Videos ==";
	for (size_t i = 0; i < videosDir.size(); i++)
	{
		ofLogNotice(videosDir.getPath(i));
		MediaSource s = {videosDir.getPath(i), SourceType::Video};
		mediaSources.push_back(s);
	}

	for (int i = 0; i < VIDEO_PLAYERS; i++)
	{
		players[i].setPlayer(ofPtr<ofGstVideoPlayer>(new ofGstVideoPlayer));
		players[i].setPixelFormat(OF_PIXELS_RGB);
	}

	int index = (int)ofRandom(videosDir.size());
	players[current_video].load(videosDir.getPath(index));

	frameTexture.allocate(W, H, GL_RGBA8);

	if (players[current_video].isLoaded())
	{
		players[current_video].play();
		width = players[current_video].getWidth();
		height = players[current_video].getHeight();
		ofLog() << "video loaded, size " << width << ", " << height;
	}

	ofLog() << "== Images ==";
	string pathImages = "images/moon/";
	imagesDir.open(pathImages);
	imagesDir.listDir();
	imagesDir.sort();

	for (size_t i = 0; i < imagesDir.size(); i++)
	{
		ofLog() << imagesDir.getPath(i);
		MediaSource s = {imagesDir.getPath(i), SourceType::Image};
		mediaSources.push_back(s);
	}

	ofLog() << "== ImageSources ==";
	for (size_t i = 0; i < mediaSources.size(); i++)
	{
		ofLog() << i << ": " << mediaSources[i].path;
		gui->sourceDropdown->add((int)i, mediaSources[i].path);
		gui->destinationDropdown->add((int)i, mediaSources[i].path);
	}

	ofLog() << "allocating FBOs";
	fbo.allocate(W, H, GL_RGBA8);
	seedFbo.allocate(W, H, GL_RGBA8);
	reactionFbo.allocate(W, H, GL_RGBA8);
	compFbo.allocate(W, H, GL_RGBA8);

	plane.set(W, H, 10, 10);
	plane.mapTexCoords(0, 0, width, height);
	plane.setScale(1, -1, 1);
	plane.setPosition(plane.getWidth() / 2, plane.getHeight() / 2, 0);

	ofLog() << "allocating textures";
	reactionTexture.allocate(W, H, GL_RGBA8);
	reactionTexture.bindAsImage(2, GL_WRITE_ONLY);
	reaction.allocate(W, H, OF_IMAGE_COLOR);

	ofLog() << "loading shaders";
	shader.load("shaders/shader");
	seedShader.load("shaders/shader.vert", "shaders/seed.frag");
	compShader.load("shaders/shader.vert", "shaders/comp.frag");

	computeShader.setupShaderFromFile(GL_COMPUTE_SHADER, "shaders/computeshader.cs");
	computeShader.linkProgram();

	A1.allocate(W * H * sizeof(float), A1cpu, GL_STATIC_DRAW);
	A2.allocate(W * H * sizeof(float), A2cpu, GL_STATIC_DRAW);

	A1.bindBase(GL_SHADER_STORAGE_BUFFER, 0);
	A2.bindBase(GL_SHADER_STORAGE_BUFFER, 1);

	debug = false;
	controls = true;

	ofLog() << "\n== MIDI In Ports:";
	midiIn.listInPorts();
	auto midiDevices = midiIn.getInPortList();
	gui->midiDropdown->enableCollapseOnSelection();
	for (size_t i = 0; i < midiDevices.size(); i++)
	{
		ofLog() << midiDevices[i];
		gui->midiDropdown->add((int)i, midiDevices[i].substr(0, 20));
	}

	gui->midiDropdown->addListener(this, &ofApp::selectMidiDevice);

	if (midiIn.getNumInPorts() > 1)
	{
		gui->midiDropdown->setSelectedValueByIndex(1, true);
	}
	else if (midiIn.getNumInPorts() == 1)
	{
		gui->midiDropdown->setSelectedValueByIndex(0, true);
	}

	ofLog() << "\n== Sound Streams:";
	// stream.printDeviceList();
	// ofxSoundUtils::printInputSoundDevices();
	// ofLog() << "";

	int bufferSize = 512;
	ofSoundStreamSettings streamSettings;
	streamSettings.setApi(ofSoundDevice::PULSE);
	streamSettings.numInputChannels = 2;
	streamSettings.numOutputChannels = 2;
	streamSettings.sampleRate = 48000;
	streamSettings.bufferSize = bufferSize;
	streamSettings.numBuffers = 4;
	stream.setup(streamSettings);
	stream.setInput(input);
	stream.setOutput(output);

	fft.setup(bufferSize);
	input.connectTo(fft).connectTo(output);

	ofSetFrameRate(30);
	ofHideCursor();
}

//--------------------------------------------------------------
void ofApp::update()
{

	if (pause)
		return;
	ofSetColor(255);

	if (loading_video >= 0)
	{
		if (players[loading_video].getPixels().isAllocated())
		{
			players[current_video].close();
			current_video = loading_video;
			loading_video = -1;

			players[current_video].play();
			players[current_video].setSpeed(0.5);
			jumpRandomPoint();
			width = players[current_video].getWidth();
			height = players[current_video].getHeight();
			frameTexture.allocate(width, height, GL_RGBA8);
			ofLog() << "video loaded, size " << width << ", " << height;
		}
	}

	if (players[current_video].isLoaded())
	{
		players[current_video].update();
		if (players[current_video].isFrameNew())
		{
			frameTexture = players[current_video].getTexture();
		}
	}

	updateFFTBins();

	float threshold = gui->threshold.currentValue + gui->thresholdMod * ofMap(max(0.0f, fftBins[0] - gui->fftThreshold), 0.0, 4.0, 0.0, 1.0, true);
	float seed = gui->seed.currentValue + gui->seedMod * ofMap(max(0.0f, fftBins[0] - gui->fftThreshold), 0.0, 4.0, 0.0, 1.0, true);
	float decay = gui->decay.currentValue + gui->decayMod * ofMap(max(0.0f, fftBins[0] - gui->fftThreshold), 0.0, 4.0, 0.0, 1.0, true);
	float reaction = gui->reaction.currentValue + gui->reactionMod * ofMap(max(0.0f, fftBins[0] - gui->fftThreshold), 0.0, 4.0, 0.0, 1.0, true);

	ofColor col = gui->center;
	seedFbo.begin();
	seedShader.begin();
	seedShader.setUniformTexture("image", frameTexture, 1);
	seedShader.setUniform1f("threshold", threshold);
	seedShader.setUniform3f("center", col.r / 255.0, col.g / 255.0, col.b / 255.0);
	plane.draw();
	seedShader.end();
	seedFbo.end();

	reactionFbo.begin();
	ofClear(0, 0, 0, 0);
	reactionTexture.draw(0, 0);
	reactionFbo.end();

	static int c = 1;
	c = 1 - c;

	A1.bindBase(GL_SHADER_STORAGE_BUFFER, c);
	A2.bindBase(GL_SHADER_STORAGE_BUFFER, 1 - c);

	computeShader.begin();
	computeShader.setUniform1f("seed", seed);
	computeShader.setUniform1f("decay", decay);
	computeShader.setUniform1f("reaction", reaction);
	computeShader.setUniform2i("resolution", W, H);
	computeShader.setUniform1f("elapsedTime", ofGetElapsedTimef());
	computeShader.setUniform1i("react", int(gui->react.get()));
	computeShader.setUniformTexture("seedSource", seedFbo.getTexture(), 3);
	computeShader.setUniformTexture("reactPrev", reactionFbo.getTexture(), 4);
	computeShader.dispatchCompute(W / 16, H / 16, 1);
	computeShader.end();
}

//--------------------------------------------------------------
void ofApp::draw()
{

	if (pause)
		return;

	ofBackground(0);

	fbo.begin();
	{
		ofClear(0);
		shader.begin();
		{
			shader.setUniformTexture("image", frameTexture, 1);
			plane.draw();
		}
		shader.end();
	}
	fbo.end();

	float level = gui->level.currentValue + gui->levelMod.get() * ofMap(std::max(0.0f, fftBins[0] - gui->fftThreshold.get()), 0.0, 4.0, 0.0, 100.0, true);

	compFbo.begin();
	{
		ofClear(0);
		compShader.begin();
		{
			compShader.setUniformTexture("image", frameTexture, 1);
			compShader.setUniformTexture("reaction", reactionFbo.getTexture(), 2);
			compShader.setUniform2i("imageResolution", width, height);
			compShader.setUniform2i("reactionResolution", W, H);
			compShader.setUniform1f("level", level);
			plane.draw();
		}
		compShader.end();
	}
	compFbo.end();

	fbo.readToPixels(gui->fbo);
	seedFbo.readToPixels(gui->seedFbo);
	reactionFbo.readToPixels(gui->reactionFbo);
	compFbo.readToPixels(gui->compFbo);

	ofSetColor(255, ofMap(gui->fade.currentValue, 0.0, 1.0, 0, 255));
	compFbo.draw(0, 0, ofGetWidth() * 1.2, ofGetHeight() * 1.2);

	gui->fps = ofGetFrameRate();
	gui->vol = smoothedVol;
	gui->drawBins = fft.middleBins[0];

	for (int i = 0; i < N_BINS; i++)
	{
		gui->fftBins[i] = fftBins[i];
	}
}

//--------------------------------------------------------------
void ofApp::updateFFTBins()
{

	int spacing = static_cast<int>(fft.bufferSize / N_BINS);

	for (int i = 0; i < N_BINS; i++)
	{
		fftBinsPrev[i] = fftBins[i];
		fftBins[i] = 0.0;

		for (int j = i * spacing; j < i * spacing + spacing; j++)
			fftBins[i] += fft.middleBins[0][j];

		fftBins[i] = (1.0 - gui->fftSmooth) * fftBins[i] + gui->fftSmooth * fftBinsPrev[i];
	}
}

void ofApp::selectMidiDevice(int &deviceName)
{
	ofLog() << "selectMidiDevice(): " << deviceName;
	midiIn.openPort(deviceName);
	midiIn.addListener(this);
}

void ofApp::newMidiMessage(ofxMidiMessage &msg)
{

	gui->lastMidi = ofxMidiMessage::getStatusString(msg.status) + "\tctl: " + ofToString(msg.control) + "\tval: " + ofToString(msg.value);

	if (msg.status != MIDI_CONTROL_CHANGE)
		return;

	// --- Knob Controls ---
	if (msg.control == 49)
		gui->level.targetValue = ofMap(msg.value, 0, 127, 0, 200);

	else if (msg.control == 50)
		gui->seed.targetValue = ofMap(msg.value, 0, 127, 0, 1);

	else if (msg.control == 51)
		gui->threshold.targetValue = ofMap(msg.value, 0, 127, 0, 3);

	else if (msg.control == 52)
		gui->reaction.targetValue = ofMap(msg.value, 0, 127, 0, 1);

	else if (msg.control == 53)
		gui->decay.targetValue = ofMap(msg.value, 0, 127, 0, 1);

	else if (msg.control == 84)
		gui->fade.targetValue = ofMap(msg.value, 0, 127, 0, 1);

	else if (msg.control == 77)
		gui->levelMod.set(ofMap(msg.value, 0, 127, 0, 1));

	else if (msg.control == 78)
		gui->seedMod.set(ofMap(msg.value, 0, 127, 0, 1));

	else if (msg.control == 79)
		gui->thresholdMod.set(ofMap(msg.value, 0, 127, 0, 1));

	else if (msg.control == 80)
		gui->reactionMod.set(ofMap(msg.value, 0, 127, 0, 1));

	else if (msg.control == 81)
		gui->decayMod.set(ofMap(msg.value, 0, 127, 0, 1));

	// --- Pad Controls ---
	// else if(msg.control == 12){
	// 	// saving parameters to Scene
	// 	if(msg.value > 0){
	// 		saving = true;
	// 	} else {
	// 		saving = false;
	// 	}
	// }

	// else if(msg.control == 13){
	// 	if(msg.value > 0){
	// 		loadRandomVideo(videosDir);
	// 	}
	// }

	// else if(msg.control == 14){
	// 	if(msg.value > 0){
	// 		loadRandomVideo(dirLament);
	// 	}
	// }

	// else if(msg.control == 15){
	// 	if(msg.value > 0){
	// 		jumpRandomPoint();
	// 	}
	// }

	// else if(msg.control >= 8 && msg.control < 12){
	// 	if(msg.value > 0){
	// 		if(saving){
	// 			saveScene(msg.control - 8);
	// 		} else {
	// 			loadScene(msg.control - 8);
	// 		}
	// 	}
	// }
}

void ofApp::saveScene(int number)
{
	ofLog() << "saving to Scene " << number;
	if (number < 0 || number > 3)
		return;

	Scene newScene;
	newScene.seed = gui->seed.targetValue.get();
	newScene.threshold = gui->threshold.targetValue.get();
	newScene.decay = gui->decay.targetValue.get();
	newScene.reaction = gui->reaction.targetValue.get();
	newScene.level = gui->level.targetValue.get();

	scenes[number] = newScene;
}

void ofApp::loadScene(int number)
{
	ofLog() << "loading Scene " << number;
	if (number < 0 || number > 3)
		return;

	gui->seed.targetValue = scenes[number].seed;
	gui->threshold.targetValue = scenes[number].threshold;
	gui->decay.targetValue = scenes[number].decay;
	gui->reaction.targetValue = scenes[number].reaction;
	gui->level.targetValue = scenes[number].level;
}

void ofApp::loadVideo(string path)
{
	int nextPlayer = (current_video + 1) % VIDEO_PLAYERS;
	players[nextPlayer].loadAsync(path);
	players[nextPlayer].setVolume(0.0);
	players[nextPlayer].setLoopState(OF_LOOP_NORMAL);
	players[nextPlayer].setPixelFormat(OF_PIXELS_RGB);
	loading_video = nextPlayer;
}

void ofApp::loadRandomVideo(ofDirectory dir)
{
	int index = (int)ofRandom(dir.size());
	ofLog() << "loadRandomVideo, index " << index;
	loadVideo(dir.getPath(index));
}

void ofApp::jumpRandomPoint()
{
	if (players[current_video].isLoaded())
	{
		float curr_pos = (players[current_video].getPosition() + ofRandom(0.1, 0.8));
		if (curr_pos >= 1.0)
			curr_pos -= 1.0;
		players[current_video].setPosition(curr_pos);
		players[current_video].play();
	}
}

//--------------------------------------------------------------
void ofApp::exit()
{
	midiIn.closePort();
	midiIn.removeListener(this);
	for (int i = 0; i < VIDEO_PLAYERS; i++)
		players[i].close();
}

//--------------------------------------------------------------
void ofApp::keyPressed(int key)
{

	if (key == ' ')
	{
		// debug = !debug;
		pause = !pause;
	}
	else if (key == 'c')
	{
		// controls = !controls;
	}
	else if (key == 'x')
	{
		screenshot.grabScreen(0, 0, ofGetWidth(), ofGetHeight());
		screenshot.save("screencapture_" + ofToString(ofGetUnixTime()) + ".png");
	}
	else if (key == 'h')
	{
		loadRandomVideo(videosDir);
		// } else if(key == 'l'){
		// 	loadRandomVideo(dirLament);
		// } else if(key == 'm'){
		// 	loadRandomVideo(dirMoon);
	}
	else if (key == 'b')
	{
		jumpRandomPoint();
	}
}

//--------------------------------------------------------------
void ofApp::audioIn(ofSoundBuffer &input)
{

	float curVol = 0.0;

	// samples are "interleaved"
	int numCounted = 0;

	// lets go through each sample and calculate the root mean square which is a rough way to calculate volume
	for (size_t i = 0; i < input.getNumFrames(); i++)
	{
		float left = input[i * 2] * 0.5;
		float right = input[i * 2 + 1] * 0.5;

		curVol += left * left;
		curVol += right * right;
		numCounted += 2;
	}

	// this is how we get the mean of rms :)
	curVol /= (float)numCounted;

	// this is how we get the root of rms :)
	curVol = sqrt(curVol);

	// ofLog() << curVol;

	smoothedVol *= 0.93;
	smoothedVol += 0.07 * curVol;
}

//--------------------------------------------------------------
void ofApp::keyReleased(int key)
{
}

//--------------------------------------------------------------
void ofApp::mouseMoved(int x, int y)
{
}

//--------------------------------------------------------------
void ofApp::mouseDragged(int x, int y, int button)
{
}

//--------------------------------------------------------------
void ofApp::mousePressed(int x, int y, int button)
{
}

//--------------------------------------------------------------
void ofApp::mouseReleased(int x, int y, int button)
{
}

//--------------------------------------------------------------
void ofApp::mouseEntered(int x, int y)
{
}

//--------------------------------------------------------------
void ofApp::mouseExited(int x, int y)
{
}

//--------------------------------------------------------------
void ofApp::windowResized(int w, int h)
{
}

//--------------------------------------------------------------
void ofApp::gotMessage(ofMessage msg)
{
}

//--------------------------------------------------------------
void ofApp::dragEvent(ofDragInfo dragInfo)
{
}
