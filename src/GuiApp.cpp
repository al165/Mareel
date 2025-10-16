#include "GuiApp.h"

#define SMOOTH_TIME_S 4.0
#define W 1920
#define H 1080

void GuiApp::setup(){

    midiDropdown = make_unique<ofxDropdown_<int>>("Midi Devices");
    midiDropdown->enableCollapseOnSelection();
    midiDropdown->disableMultipleSelection();

    sourceDropdown = make_unique<ofxDropdown_<int>>("Sources");
    sourceDropdown->enableCollapseOnSelection();
    sourceDropdown->disableMultipleSelection();

    destinationDropdown = make_unique<ofxDropdown_<int>>("Destination");
    destinationDropdown->enableCollapseOnSelection();
    destinationDropdown->disableMultipleSelection();

    parameters.setName("parameters");
    parameters.add(level.targetValue.set("level", 100.0, 0.0, 1000.0)); 
    parameters.add(seed.targetValue.set("seed", 1.0, 0.0, 1.0));
    parameters.add(threshold.targetValue.set("threshold", 0.3, 0.0, 3.0));
    parameters.add(reaction.targetValue.set("reaction", 0.84, 0.0, 1.0));
    parameters.add(decay.targetValue.set("decay", 0.98, 0.0, 1.0));
    parameters.add(fade.targetValue.set("fade", 1.0, 0.0, 1.0));
    parameters.add(react.set("react", true)); 

    mods.setName("modifiers");
    mods.add(levelMod.set("levelMod", 0.0, 0.0, 1.0));
    mods.add(seedMod.set("seedMod", 0.0, 0.0, 1.0));
    mods.add(thresholdMod.set("thresholdMod", 0.0, 0.0, 1.0));
    mods.add(reactionMod.set("reactionMod", 0.0, 0.0, 1.0));
    mods.add(decayMod.set("decayMod", 0.0, 0.0, 1.0));
    mods.add(fftSmooth.set("fftSmooth", 0.4, 0.0, 1.0));
    mods.add(fftThreshold.set("fftThreshold", 0.8, 0.0, 3.0));

    gui.setup();
    gui.add(midiDropdown.get());
    gui.add(parameters);
    gui.add(center.setup("center", ofColor(255), ofColor(0), ofColor(255)));
    gui.add(mods);
    gui.add(sourceDropdown.get());
    gui.add(destinationDropdown.get());

    ofBackground(0);
    ofSetVerticalSync(false);

    seed.smoother = new parameterSmoother(SMOOTH_TIME_S, 30);
    threshold.smoother = new parameterSmoother(SMOOTH_TIME_S, 30);
    reaction.smoother = new parameterSmoother(SMOOTH_TIME_S, 30);
    decay.smoother = new parameterSmoother(SMOOTH_TIME_S, 30);
    level.smoother = new parameterSmoother(SMOOTH_TIME_S, 30);
    fade.smoother = new parameterSmoother(SMOOTH_TIME_S, 30);

    fbo.allocate(W, H, GL_RGB8);
    seedFbo.allocate(W, H, GL_RGB8);
    reactionFbo.allocate(W, H, GL_RGB8);
    compFbo.allocate(W, H, GL_RGB8);
}

void GuiApp::update(){
    seed.currentValue = seed.smoother->process(seed.targetValue.get());
    threshold.currentValue = threshold.smoother->process(threshold.targetValue.get());
    reaction.currentValue = reaction.smoother->process(reaction.targetValue.get());
    decay.currentValue = decay.smoother->process(decay.targetValue.get());
    level.currentValue = level.smoother->process(level.targetValue.get());
    fade.currentValue = fade.smoother->process(fade.targetValue.get());
}

void GuiApp::draw(){

    ofTexture fboTex, seedTex, reactionTex, compTex;

    if(fbo.isAllocated()){
        fboTex.loadData(fbo);
        fboTex.draw(0, 0, ofGetWidth()/2, ofGetHeight()/2);
    }

    if(seedFbo.isAllocated()){
        seedTex.loadData(seedFbo);
        seedTex.draw(ofGetWidth()/2, 0, ofGetWidth()/2, ofGetHeight()/2);
    }


    if(reactionFbo.isAllocated()){
        reactionTex.loadData(reactionFbo);
        reactionTex.draw(0, ofGetHeight()/2, ofGetWidth()/2, ofGetHeight()/2);
    }

    if(compFbo.isAllocated()){
        compTex.loadData(compFbo);
        compTex.draw(ofGetWidth()/2, ofGetHeight()/2, ofGetWidth()/2, ofGetHeight()/2);
    }


    gui.draw();
    drawFFT();

    string status = "FPS: " + ofToString(fps, 2) + " Vol: " + ofToString(vol, 4);
    ofDrawBitmapStringHighlight(status, ofGetWidth() - status.length()*8, 10);
    ofDrawBitmapStringHighlight(lastMidi, 0, ofGetHeight() - 10);
}

void GuiApp::drawFFT(){
    ofMesh m;
    m.clear();
    m.setMode(OF_PRIMITIVE_LINE_STRIP);

    bool bDrawLogScale = false;

    ofRectangle r = ofRectangle(0, ofGetHeight() - 50, 200, 40);

    int n = drawBins.size();
    float offset = r.getMaxY();
    float xinc = r.width/n;
    for (int i = 0; i < n; i++) {
        if (bDrawLogScale) {
            ofVec3f v;
            v.x = ofMap(log10(i+1), 0, log10(n), r.x, r.getMaxX());
            v.y = ofMap(log10(drawBins[i]+1), 0, log10(2), offset, r.y);
            m.addVertex(v);
        }else{
            m.addVertex(ofVec3f(i*xinc+r.x, offset - drawBins[i]*r.height ));
        }
        m.addColor(ofFloatColor::red);
    }
    ofPushStyle();
    // ofNoFill();
    ofSetColor(ofColor(0, 200));
    ofFill();
    ofDrawRectangle(r);
    ofSetColor(ofColor(200));

    int spacing = n / N_BINS;
    for(int i = 0; i < N_BINS; i++){
        float x, y, w, h;
        w = r.width/N_BINS;
        h = fftBins[i]*r.height;
        x = i*w + r.x;
        y = offset - h;
        ofDrawRectangle(x, y, w, h);
    }

    ofSetColor(ofColor::blue);
    ofDrawLine(r.x, offset - r.height*fftThreshold, r.getRight(), offset - r.height*fftThreshold);

    m.draw();
    ofPopStyle();

}