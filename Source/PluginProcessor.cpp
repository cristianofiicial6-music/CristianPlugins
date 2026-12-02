#include "PluginProcessor.h"
#include "PluginEditor.h"
namespace {
const std::array<float,8> freqs {80,160,320,640,1200,2500,5000,10000};
juce::String pid(int i,const juce::String& s){return "eq"+juce::String(i+1)+s;}
}
VocalStudioProAudioProcessor::VocalStudioProAudioProcessor()
: AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
  parameters(*this,nullptr,"PARAMETERS",createParameterLayout()) {}
juce::AudioProcessorValueTreeState::ParameterLayout VocalStudioProAudioProcessor::createParameterLayout(){
 using F=juce::AudioParameterFloat; using B=juce::AudioParameterBool; using C=juce::AudioParameterChoice;
 std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
 p.push_back(std::make_unique<C>("key","Key",juce::StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},0));
 p.push_back(std::make_unique<C>("scale","Scale",juce::StringArray{"Major","Minor"},0));
 for(int i=0;i<8;++i){
  p.push_back(std::make_unique<B>(pid(i,"On"),"EQ band on",true));
  p.push_back(std::make_unique<F>(pid(i,"Freq"),"EQ frequency",juce::NormalisableRange<float>(20,20000,1,0.25f),freqs[(size_t)i]));
  p.push_back(std::make_unique<F>(pid(i,"Gain"),"EQ gain",-18.0f,18.0f,0.0f));
  p.push_back(std::make_unique<F>(pid(i,"Q"),"EQ Q",0.2f,8.0f,0.8f));
 }
 p.push_back(std::make_unique<B>("reverbOn","Reverb enabled",true));
 p.push_back(std::make_unique<F>("reverbMix","Reverb mix",0.0f,1.0f,0.18f));
 p.push_back(std::make_unique<F>("reverbRoom","Room size",0.0f,1.0f,0.55f));
 p.push_back(std::make_unique<F>("reverbDamping","Damping",0.0f,1.0f,0.45f));
 p.push_back(std::make_unique<F>("reverbWidth","Width",0.0f,1.0f,0.9f));
 p.push_back(std::make_unique<B>("delayOn","Delay enabled",true));
 p.push_back(std::make_unique<F>("delayMix","Delay mix",0.0f,1.0f,0.12f));
 p.push_back(std::make_unique<F>("delayFeedback","Delay feedback",0.0f,0.92f,0.32f));
 p.push_back(std::make_unique<F>("delayTime","Delay time ms",40.0f,1200.0f,375.0f));
 p.push_back(std::make_unique<B>("delaySync","Sync to host",true));
 p.push_back(std::make_unique<C>("delayDivision","Note division",juce::StringArray{"1/1","1/2","1/4","1/8","1/8D","1/8T","1/16","1/16T"},4));
 return {p.begin(),p.end()};
}
void VocalStudioProAudioProcessor::prepareToPlay(double sr,int block){
 sampleRate=sr; maxDelay=juce::jmax(2,(int)(sr*2.0)); pitchBuffer.assign(4096,0.0f); pitchWrite=0;
 for(auto& line:delayLines) line.assign((size_t)maxDelay,0.0f);
 delayWrite={0,0}; for(auto& ch:filters) for(auto& f:ch) f.reset();
 reverb.reset(); reverb.setSampleRate(sr); juce::ignoreUnused(block); updateFilters();
}
void VocalStudioProAudioProcessor::releaseResources(){reverb.reset();for(auto& l:delayLines)std::fill(l.begin(),l.end(),0.0f);}
bool VocalStudioProAudioProcessor::isBusesLayoutSupported(const BusesLayout& l)const{
 auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();return in==out&&(out==juce::AudioChannelSet::mono()||out==juce::AudioChannelSet::stereo());
}
void VocalStudioProAudioProcessor::updateFilters(){
 for(int b=0;b<8;++b){
  auto f=parameters.getRawParameterValue(pid(b,"Freq"))->load();
  auto g=parameters.getRawParameterValue(pid(b,"Gain"))->load();
  auto q=parameters.getRawParameterValue(pid(b,"Q"))->load();
  auto c=juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate,juce::jlimit(20.0f,(float)sampleRate*0.45f,f),q,juce::Decibels::decibelsToGain(g));
  for(auto& channel:filters) *channel[(size_t)b].coefficients=*c;
 }
}
void VocalStudioProAudioProcessor::analysePitch(const juce::AudioBuffer<float>& b){
 if(pitchBuffer.empty()||b.getNumSamples()==0)return;
 auto* x=b.getReadPointer(0);
 for(int i=0;i<b.getNumSamples();++i){pitchBuffer[(size_t)pitchWrite]=x[i];pitchWrite=(pitchWrite+1)%4096;}
 // Analyse every ~1024 samples; autocorrelation is a tracker only, not a pitch shifter.
 static int count=0;count+=b.getNumSamples();if(count<1024)return;count%=1024;
 int bestLag=0;float best=0;int lo=juce::jmax(1,(int)(sampleRate/900.0)),hi=juce::jmin(200,(int)(sampleRate/70.0));
 for(int lag=lo;lag<=hi;++lag){float corr=0,a=0,c=0;for(int n=0;n<1024;n+=4){float u=pitchBuffer[(size_t)((pitchWrite+n)%4096)],v=pitchBuffer[(size_t)((pitchWrite+n-lag+4096)%4096)];corr+=u*v;a+=u*u;c+=v*v;}float norm=corr/std::sqrt(juce::jmax(1.0e-12f,a*c));if(norm>best){best=norm;bestLag=lag;}}
 if(bestLag>0&&best>0.55f){
  int midi=(int)std::round(69+12*std::log2((sampleRate/bestLag)/440.0));int key=(int)parameters.getRawParameterValue("key")->load();bool minor=parameters.getRawParameterValue("scale")->load()>0.5f;
  const std::array<int,7> major{0,2,4,5,7,9,11},minorNotes{0,2,3,5,7,8,10};const auto& scale=minor?minorNotes:major;
  int target=midi,dist=99;for(int oct=-1;oct<=1;++oct)for(int n:scale){int candidate=key+n+12*((midi/12)+oct);if(std::abs(candidate-midi)<dist){dist=std::abs(candidate-midi);target=candidate;}}
  detectedNote.store(midi);targetNote.store(target);pitchConfidence.store(best);
 }else pitchConfidence.store(0.0f);
}
void VocalStudioProAudioProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi){
 juce::ScopedNoDenormals noDenormals;juce::ignoreUnused(midi);int chs=getTotalNumOutputChannels(),n=b.getNumSamples();
 for(int c=getTotalNumInputChannels();c<chs;++c)b.clear(c,0,n);
 if(auto* ph=getPlayHead())if(auto pos=ph->getPosition())if(auto bpm=pos->getBpm())hostBpm.store(juce::jlimit(30.0f,300.0f,(float)*bpm));
 updateFilters();
 for(int band=0;band<8;++band)if(parameters.getRawParameterValue(pid(band,"On"))->load()>0.5f)
  for(int c=0;c<juce::jmin(2,chs);++c){auto* d=b.getWritePointer(c);for(int i=0;i<n;++i)d[i]=filters[(size_t)c][(size_t)band].processSample(d[i]);}
 if(parameters.getRawParameterValue("reverbOn")->load()>0.5f){
  reverbParams.roomSize=parameters.getRawParameterValue("reverbRoom")->load();reverbParams.damping=parameters.getRawParameterValue("reverbDamping")->load();reverbParams.width=parameters.getRawParameterValue("reverbWidth")->load();
  reverbParams.wetLevel=parameters.getRawParameterValue("reverbMix")->load();reverbParams.dryLevel=1.0f-reverbParams.wetLevel;reverbParams.freezeMode=0.0f;reverb.setParameters(reverbParams);
  if(chs>1)reverb.processStereo(b.getWritePointer(0),b.getWritePointer(1),n);else reverb.processMono(b.getWritePointer(0),n);
 }
 if(parameters.getRawParameterValue("delayOn")->load()>0.5f){
  float mix=parameters.getRawParameterValue("delayMix")->load(),fb=parameters.getRawParameterValue("delayFeedback")->load(),ms=parameters.getRawParameterValue("delayTime")->load();
  if(parameters.getRawParameterValue("delaySync")->load()>0.5f){int div=(int)parameters.getRawParameterValue("delayDivision")->load();const std::array<float,8> beats{4,2,1,0.5f,0.75f,1.0f/3,0.25f,1.0f/6};ms=(60000.0f/hostBpm.load())*beats[(size_t)juce::jlimit(0,7,div)];}
  int ds=juce::jlimit(1,maxDelay-1,(int)(sampleRate*ms/1000.0f));
  for(int c=0;c<juce::jmin(2,chs);++c){auto* d=b.getWritePointer(c);auto& line=delayLines[(size_t)c];auto& w=delayWrite[(size_t)c];for(int i=0;i<n;++i){int r=(w-ds+maxDelay)%maxDelay;float echo=line[(size_t)r],dry=d[i];line[(size_t)w]=dry+echo*fb;d[i]=dry*(1-mix)+echo*mix;w=(w+1)%maxDelay;}}
 }
 analysePitch(b);
}
juce::AudioProcessorEditor* VocalStudioProAudioProcessor::createEditor(){return new VocalStudioProAudioProcessorEditor(*this);}
void VocalStudioProAudioProcessor::getStateInformation(juce::MemoryBlock& dest){if(auto xml=parameters.copyState().createXml())copyXmlToBinary(*xml,dest);}
void VocalStudioProAudioProcessor::setStateInformation(const void* data,int size){if(auto xml=getXmlFromBinary(data,size))if(xml->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*xml));}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new VocalStudioProAudioProcessor();}
