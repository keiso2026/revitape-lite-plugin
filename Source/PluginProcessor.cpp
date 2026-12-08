#include "PluginProcessor.h"
#include "PluginEditor.h"

// =====================================================================
// Processor skeleton (shared template code, based on ReviComp 2A
// v1.0.1). Sections you normally edit are marked PLUGIN-SPECIFIC:
//   1. createParameterLayout() - this plugin's parameters and the
//      factory preset NAME list (10 or more, standing rule)
//   2. applyFactoryPreset()    - the factory preset VALUES
//   3. processBlock()          - pushing smoothed values into the DSP
// Everything else (snapshots, A/B, state, bypass crossfade) is
// common code: keep it as-is unless a plugin truly needs otherwise.
// =====================================================================

ReviTapeLiteAudioProcessor::ReviTapeLiteAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"Parameters",createParameterLayout())
{
 bypassParameter=apvts.getRawParameterValue(bypassParameterID); mixParameter=apvts.getRawParameterValue(mixParameterID);
 outputParameter=apvts.getRawParameterValue(outputParameterID); presetParameter=apvts.getRawParameterValue(presetParameterID);
 // === PLUGIN-SPECIFIC: fetch this plugin's raw parameter pointers ===
 machineParameter=apvts.getRawParameterValue(machineParameterID); tapeParameter=apvts.getRawParameterValue(tapeParameterID);
 speedParameter=apvts.getRawParameterValue(speedParameterID); driveParameter=apvts.getRawParameterValue(driveParameterID);
 biasParameter=apvts.getRawParameterValue(biasParameterID); wowParameter=apvts.getRawParameterValue(wowParameterID);
 noiseParameter=apvts.getRawParameterValue(noiseParameterID); calParameter=apvts.getRawParameterValue(calParameterID);
}
ReviTapeLiteAudioProcessor::~ReviTapeLiteAudioProcessor(){}

juce::AudioProcessorValueTreeState::ParameterLayout ReviTapeLiteAudioProcessor::createParameterLayout()
{
 juce::AudioProcessorValueTreeState::ParameterLayout layout;
 auto pct=juce::AudioParameterFloatAttributes().withLabel("%").withStringFromValueFunction([](float v,int){return juce::String((int)std::lround(v))+" %";});
 layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{bypassParameterID,1},"Bypass",false));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{mixParameterID,1},"Mix",juce::NormalisableRange<float>(0.0f,100.0f,0.5f),100.0f,pct));
 // Output is -24 to +24 dB for ReviTape Lite (as in ReviTape).
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{outputParameterID,1},"Output",juce::NormalisableRange<float>(-24.0f,24.0f,0.1f),0.0f,juce::AudioParameterFloatAttributes().withLabel("dB").withStringFromValueFunction([](float v,int){return juce::String(v,1)+" dB";})));
 // === PLUGIN-SPECIFIC: ReviTape Lite parameters ===
 auto dbAttr=juce::AudioParameterFloatAttributes().withLabel("dB").withStringFromValueFunction([](float v,int){return juce::String(v,1)+" dB";});
 // Machine / Tape choices: same lists and indices as ReviTape.
 layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{machineParameterID,1},"Machine",juce::StringArray{"Swiss MTR","Japanese MTR","American Master","American Tube","Swiss Tube","American MTR","Swiss Modern"},0));
 layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{tapeParameterID,1},"Tape",juce::StringArray{"456","GP9","911","206","111"},0));
 layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{speedParameterID,1},"Speed",juce::StringArray{"7.5 ips","15 ips","30 ips"},1));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{driveParameterID,1},"Drive",juce::NormalisableRange<float>(-12.0f,24.0f,0.1f),0.0f,dbAttr));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{biasParameterID,1},"Bias",juce::NormalisableRange<float>(-50.0f,50.0f,0.5f),0.0f));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{wowParameterID,1},"Wow/Flutter",juce::NormalisableRange<float>(0.0f,100.0f,0.5f),0.0f,pct));
 layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{noiseParameterID,1},"Noise",juce::NormalisableRange<float>(0.0f,100.0f,0.5f),0.0f,pct));
 layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{calParameterID,1},"Cal",juce::StringArray{"+3","+6","+9"},1));

 // Factory preset selector. The editor reads these names back from
 // this parameter, so this list is the single source of truth.
 // Standing rule: 10 or more factory presets from v1.0 (Lite has 12).
 layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{presetParameterID,1},"Preset",juce::StringArray{
   // === PLUGIN-SPECIFIC: ReviTape Lite factory presets ===
   "Init","Master Glue","Warm Bus","Hot Print","Clean Master","Vocal Tape",
   "Punchy Drums","Bass Weight","Acoustic Natural","Vintage Tube","Lo-Fi Reel","Hot Vocal Print"
 },0));
 return layout;
}

void ReviTapeLiteAudioProcessor::setParameterValue(const char* id,float v){ if(auto* p=apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); }

// Snapshots cover EVERY parameter except the preset selector, so new
// plugin parameters are included automatically - no list to maintain.
// (Lite has no routing-identity parameters, so there are no
// exclusions like ReviTape's Deck / Track.)
keisoplug::ParameterSnapshot ReviTapeLiteAudioProcessor::captureParameterSnapshot()
{
 keisoplug::ParameterSnapshot s; s.initialised=true;
 for(auto* p:getParameters()) if(auto* rp=dynamic_cast<juce::RangedAudioParameter*>(p))
 { if(rp->paramID==presetParameterID) continue; s.values[rp->paramID]=rp->convertFrom0to1(rp->getValue()); }
 return s;
}
void ReviTapeLiteAudioProcessor::applyParameterSnapshot(const keisoplug::ParameterSnapshot& s)
{
 if(!s.initialised) return;
 for(auto* p:getParameters()) if(auto* rp=dynamic_cast<juce::RangedAudioParameter*>(p))
 { auto it=s.values.find(rp->paramID); if(it!=s.values.end()) rp->setValueNotifyingHost(rp->convertTo0to1(it->second)); }
}
void ReviTapeLiteAudioProcessor::setActiveABSlot(int slot){ slot=juce::jlimit(0,1,slot); if(slot==activeABSlot) return; auto cur=captureParameterSnapshot(); (activeABSlot==0?abSlotA:abSlotB)=cur; activeABSlot=slot; auto& inc=(slot==0?abSlotA:abSlotB); if(!inc.initialised) inc=cur; else applyParameterSnapshot(inc); }
void ReviTapeLiteAudioProcessor::copyABSlotAToB(){ if(activeABSlot==0||!abSlotA.initialised) abSlotA=captureParameterSnapshot(); abSlotB=abSlotA; }
bool ReviTapeLiteAudioProcessor::saveUserPreset(const juce::String& n){ return keisoplug::saveUserPreset(n,captureParameterSnapshot()); }
bool ReviTapeLiteAudioProcessor::loadUserPreset(const juce::String& n){ keisoplug::ParameterSnapshot s; if(!keisoplug::loadUserPreset(n,s)) return false; applyParameterSnapshot(s); return true; }

// --- Tape Level meter guides ---
// Per-tape guide values for the model (same as ReviTape): the
// approx. 3% THD (MOL) ceiling above the tape's reference level,
// and the recommended peak ceiling (top of the drawn "sweet zone",
// which starts at -6 dB). The reference amplitude is derived from
// the DSP model itself: in the tanh saturation model the 3% THD
// point sits at a peak of about 0.6 x the tape's knee, so
// reference = that point pulled back by the ceiling dB.
double ReviTapeLiteAudioProcessor::tapeCeilingDb (int tape)
{
    static constexpr double ceiling[5] = { 11.0, 13.0, 11.0, 8.0, 5.0 }; // 456, GP9, 911, 206, 111
    return ceiling[juce::jlimit (0, 4, tape)];
}
double ReviTapeLiteAudioProcessor::tapeSweetTopDb (int tape)
{
    static constexpr double sweetTop[5] = { 3.0, 5.0, 3.0, 2.0, 0.0 };
    return sweetTop[juce::jlimit (0, 4, tape)];
}
double ReviTapeLiteAudioProcessor::tapeReferenceAmp (int tape)
{
    static constexpr double knee[5] = { 1.10, 1.58, 1.04, 0.78, 0.55 }; // mirrors PluginDSP Tables::kneeByTape
    const int t = juce::jlimit (0, 4, tape);
    return 0.6 * knee[t] / std::pow (10.0, tapeCeilingDb (t) / 20.0);
}

void ReviTapeLiteAudioProcessor::applyPresetIfChanged()
{
 const int p=(int)presetParameter->load(); if(lastPreset<0){lastPreset=p;return;} if(p==lastPreset) return; lastPreset=p;
 applyFactoryPreset(p);
}
void ReviTapeLiteAudioProcessor::applyFactoryPreset(int index)
{
 // === PLUGIN-SPECIFIC: factory preset VALUES ===
 // One row per preset name in createParameterLayout(), same order.
 // Machine: 0=Swiss MTR 1=Japanese MTR 2=American Master
 // 3=American Tube 4=Swiss Tube 5=American MTR 6=Swiss Modern.
 // Tape: 0=456 1=GP9 2=911 3=206 4=111. Speed: 0=7.5 1=15 2=30 ips.
 // Cal: 0=+3 1=+6 2=+9.
 // Every row sets Machine/Tape/Speed/Cal/Drive/Bias/Wow/Noise and
 // Mix 100, so switching presets cannot leave values behind.
 // Output is never touched. Values are adapted from ReviTape's
 // corresponding presets to Lite's parameter set (no Format / NR /
 // EQ Std / Print-Thru / Mod Noise exist here; Format is fixed to
 // Half and EQ to IEC in the DSP).
 struct P{int machine; int tape; int speed; int cal; float drive; float bias; float wow; float noise;};
 static const P presets[]={
  {0,0,1,1,  0.0f,  0.0f, 0.0f, 0.0f}, // 1 Init: Swiss MTR / 456 / 15 / +6
  {0,0,2,1,  4.0f,  0.0f, 0.0f, 0.0f}, // 2 Master Glue: Swiss MTR / 456 / 30 / +6 / +4
  {0,0,1,1,  8.0f,  0.0f, 0.0f, 0.0f}, // 3 Warm Bus: Swiss MTR / 456 / 15 / +6 / +8
  {2,0,1,2, 12.0f,  0.0f, 0.0f, 0.0f}, // 4 Hot Print: American Master / 456 / 15 / +9 / +12
  {6,1,2,2,  4.0f,  0.0f, 0.0f, 0.0f}, // 5 Clean Master: Swiss Modern / GP9 / 30 / +9 / +4
  {1,0,1,1,  7.0f,  0.0f, 0.0f, 0.0f}, // 6 Vocal Tape: Japanese MTR / 456 / 15 / +6 / +7
  {5,0,1,1, 12.0f,  0.0f, 0.0f, 0.0f}, // 7 Punchy Drums: American MTR / 456 / 15 / +6 / +12
  {2,2,1,1, 10.0f,  0.0f, 0.0f, 0.0f}, // 8 Bass Weight: American Master / 911 / 15 / +6 / +10
  {1,2,2,1,  3.0f,  0.0f, 0.0f, 0.0f}, // 9 Acoustic Natural: Japanese MTR / 911 / 30 / +6 / +3
  {4,3,1,0,  7.0f,  0.0f, 0.0f, 8.0f}, // 10 Vintage Tube: Swiss Tube / 206 / 15 / +3 / +7, Noise 8
  {0,0,0,1, 12.0f,-20.0f,35.0f,20.0f}, // 11 Lo-Fi Reel: Swiss MTR / 456 / 7.5 / +6 / +12, Bias -20, Wow 35, Noise 20
  {2,0,1,2, 14.0f,  0.0f, 0.0f, 0.0f}, // 12 Hot Vocal Print: American Master / 456 / 15 / +9 / +14
 };
 const auto& pr=presets[juce::jlimit(0,(int)std::size(presets)-1,index)];
 setParameterValue(machineParameterID,(float)pr.machine); setParameterValue(tapeParameterID,(float)pr.tape);
 setParameterValue(speedParameterID,(float)pr.speed); setParameterValue(calParameterID,(float)pr.cal);
 setParameterValue(driveParameterID,pr.drive); setParameterValue(biasParameterID,pr.bias);
 setParameterValue(wowParameterID,pr.wow); setParameterValue(noiseParameterID,pr.noise);
 setParameterValue(mixParameterID,100.0f);
 // Output deliberately untouched.
}

void ReviTapeLiteAudioProcessor::prepareToPlay(double sr,int samplesPerBlock)
{
 currentSampleRate=sr;
 dsp.prepare(sr,samplesPerBlock);
 wetBuffer.setSize(2, juce::jmax(1,samplesPerBlock));
 meterLevelDb.store(-60.0f); meterPeakDb.store(-60.0f); meterPeakHoldTimer=0.0f;
 smoothedMix.reset(sr,0.005); smoothedOutput.reset(sr,0.005); smoothedBypassGain.reset(sr,0.04);
 smoothedMix.setCurrentAndTargetValue(mixParameter->load()/100.0f);
 smoothedOutput.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(outputParameter->load()));
 smoothedBypassGain.setCurrentAndTargetValue(bypassParameter->load()>0.5f?0.0f:1.0f);
 // === PLUGIN-SPECIFIC: push current values into the DSP and snap
 // its internal smoothing, so playback starts click-free ===
 dsp.setMachine((int)machineParameter->load()); dsp.setTape((int)tapeParameter->load());
 dsp.setSpeed((int)speedParameter->load()); dsp.setDriveDb(driveParameter->load());
 dsp.setBias(biasParameter->load()); dsp.setWowAmount(wowParameter->load());
 dsp.setNoiseAmount(noiseParameter->load()); dsp.setCal((int)calParameter->load());
 dsp.snapToTargets();
 lastPreset=-1;
 setLatencySamples(dsp.getLatencySamples());
}
void ReviTapeLiteAudioProcessor::releaseResources(){}
bool ReviTapeLiteAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{ const auto& in=layouts.getMainInputChannelSet(); const auto& out=layouts.getMainOutputChannelSet(); return (in==juce::AudioChannelSet::mono()||in==juce::AudioChannelSet::stereo()) && out==juce::AudioChannelSet::stereo(); }

void ReviTapeLiteAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
 juce::ScopedNoDenormals noDenormals;
 for(auto i=getTotalNumInputChannels(); i<getTotalNumOutputChannels(); ++i) buffer.clear(i,0,buffer.getNumSamples());
 applyPresetIfChanged();
 const int numIn=getTotalNumInputChannels(); const int numSamples=buffer.getNumSamples(); if(numIn<1||getTotalNumOutputChannels()<2) return;
 if(wetBuffer.getNumSamples()<numSamples) wetBuffer.setSize(2,numSamples);
 smoothedMix.setTargetValue(mixParameter->load()/100.0f);
 smoothedOutput.setTargetValue(juce::Decibels::decibelsToGain(outputParameter->load()));
 smoothedBypassGain.setTargetValue(bypassParameter->load()>0.5f?0.0f:1.0f);
 const float* inL=buffer.getReadPointer(0); const float* inR=numIn>1?buffer.getReadPointer(1):inL;
 // Copy input into the wet buffer (mono input mirrored to stereo).
 for(int n=0;n<numSamples;++n){ wetBuffer.setSample(0,n,inL[n]); wetBuffer.setSample(1,n,inR[n]); }
 // === PLUGIN-SPECIFIC: push parameter targets into the DSP once
 // per block; the DSP smooths Drive / Bias / Wow / Noise itself
 // (~5 ms) and crossfades combination coefficients (~20 ms). The
 // DSP runs even while bypassed so its state stays warm and the
 // bypass crossfade has no click on return. ===
 dsp.setMachine((int)machineParameter->load()); dsp.setTape((int)tapeParameter->load());
 dsp.setSpeed((int)speedParameter->load()); dsp.setDriveDb(driveParameter->load());
 dsp.setBias(biasParameter->load()); dsp.setWowAmount(wowParameter->load());
 dsp.setNoiseAmount(noiseParameter->load()); dsp.setCal((int)calParameter->load());
 dsp.process(wetBuffer,numSamples);
 // Tape Level meter ballistics: VU-like (fast attack ~10 ms, slow
 // release ~300 ms) plus a peak hold (~1 s, then a ~10 dB/s fall).
 // Bookkeeping on the DSP's peak tap only.
 {
   const float peak=dsp.consumeTapePeak();
   const double refAmp=tapeReferenceAmp((int)tapeParameter->load());
   const double blockDb=peak>1.0e-6f?20.0*std::log10((double)peak/refAmp):-60.0;
   const double dt=(double)numSamples/(currentSampleRate>0.0?currentSampleRate:44100.0);
   double lvl=meterLevelDb.load();
   const double coeff=blockDb>lvl?(1.0-std::exp(-dt/0.010)):(1.0-std::exp(-dt/0.300));
   lvl+=(blockDb-lvl)*coeff; meterLevelDb.store((float)lvl);
   double pk=meterPeakDb.load();
   if(blockDb>=pk){ pk=blockDb; meterPeakHoldTimer=1.0f; }
   else { meterPeakHoldTimer-=(float)dt; if(meterPeakHoldTimer<=0.0f) pk=std::max(blockDb,pk-10.0*dt); }
   meterPeakDb.store((float)pk);
 }
 float* outL=buffer.getWritePointer(0); float* outR=buffer.getWritePointer(1);
 for(int n=0;n<numSamples;++n){
   const float mix=smoothedMix.getNextValue(); const float outGain=smoothedOutput.getNextValue(); const float wetAmt=smoothedBypassGain.getNextValue();
   const float dryL=inL[n], dryR=inR[n];
   const float procL=(dryL*(1.0f-mix)+wetBuffer.getSample(0,n)*mix)*outGain;
   const float procR=(dryR*(1.0f-mix)+wetBuffer.getSample(1,n)*mix)*outGain;
   outL[n]=dryL*(1.0f-wetAmt)+procL*wetAmt;
   outR[n]=dryR*(1.0f-wetAmt)+procR*wetAmt;
 }
}
juce::AudioProcessorEditor* ReviTapeLiteAudioProcessor::createEditor(){ return new ReviTapeLiteAudioProcessorEditor(*this); }
void ReviTapeLiteAudioProcessor::getStateInformation(juce::MemoryBlock& dest){ if(auto state=apvts.copyState(); state.isValid()){ juce::ValueTree ab("ABState"); ab.setProperty("activeSlot",activeABSlot,nullptr); ab.setProperty("slotA",keisoplug::snapshotToJSONString(abSlotA),nullptr); ab.setProperty("slotB",keisoplug::snapshotToJSONString(abSlotB),nullptr); state.addChild(ab,-1,nullptr); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml,dest);} }
void ReviTapeLiteAudioProcessor::setStateInformation(const void* data,int size){ std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size)); if(xml!=nullptr&&xml->hasTagName(apvts.state.getType())){ auto tree=juce::ValueTree::fromXml(*xml); auto ab=tree.getChildWithName("ABState"); abSlotA={}; abSlotB={}; activeABSlot=0; if(ab.isValid()){ abSlotA=keisoplug::snapshotFromJSONString(ab.getProperty("slotA","").toString()); abSlotB=keisoplug::snapshotFromJSONString(ab.getProperty("slotB","").toString()); activeABSlot=juce::jlimit(0,1,(int)ab.getProperty("activeSlot",0)); } apvts.replaceState(tree); lastPreset=-1; } }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new ReviTapeLiteAudioProcessor(); }
