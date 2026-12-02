#include "PluginEditor.h"
namespace {const juce::Colour bg(0xff202226),panel(0xff292d33),blue(0xff64a9ff),white(0xffe7edf5);juce::String bandId(int i,const juce::String&s){return "eq"+juce::String(i+1)+s;}}
VocalStudioProAudioProcessorEditor::VocalStudioProAudioProcessorEditor(VocalStudioProAudioProcessor&p):AudioProcessorEditor(&p),processor(p){
 setSize(900,620);title.setText("VOCAL STUDIO PRO",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions(22,juce::Font::bold)));title.setColour(juce::Label::textColourId,white);addAndMakeVisible(title);
 tabs.setColour(juce::TabbedComponent::backgroundColourId,bg);tabs.setColour(juce::TabbedButtonBar::tabTextColourId,white);tabs.setColour(juce::TabbedButtonBar::frontTextColourId,blue);
 tabs.addTab("PITCH",panel,&pitchPage,false);tabs.addTab("EQUALIZER",panel,&eqPage,false);tabs.addTab("REVERB + DELAY",panel,&fxPage,false);tabs.addTab("TEMPO SYNC",panel,&syncPage,false);addAndMakeVisible(tabs);
 note.setText("PITCH TRACKER  ·  --",juce::dontSendNotification);note.setFont(juce::Font(juce::FontOptions(34,juce::Font::bold)));note.setColour(juce::Label::textColourId,blue);note.setJustificationType(juce::Justification::centred);pitchPage.addAndMakeVisible(note);
 key.addItemList({"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},1);scale.addItemList({"Major","Minor"},1);pitchPage.addAndMakeVisible(key);pitchPage.addAndMakeVisible(scale);
 combos.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"key",key));combos.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"scale",scale));
 for(int i=0;i<8;++i){auto& label=bandLabels[(size_t)i];label.setText("BAND "+juce::String(i+1),juce::dontSendNotification);label.setColour(juce::Label::textColourId,white);eqPage.addAndMakeVisible(label);
  style(frequency[(size_t)i]);style(gain[(size_t)i]);style(q[(size_t)i]);frequency[(size_t)i].setRange(20,20000,1);frequency[(size_t)i].setSkewFactorFromMidPoint(1000);gain[(size_t)i].setRange(-18,18,0.1);q[(size_t)i].setRange(0.2,8,0.01);
  eqPage.addAndMakeVisible(frequency[(size_t)i]);eqPage.addAndMakeVisible(gain[(size_t)i]);eqPage.addAndMakeVisible(q[(size_t)i]);
  sliders.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,bandId(i,"Freq"),frequency[(size_t)i]));
  sliders.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,bandId(i,"Gain"),gain[(size_t)i]));
  sliders.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,bandId(i,"Q"),q[(size_t)i]));
 }
 auto attach=[this](juce::Slider&s,const juce::String&id){style(s);fxPage.addAndMakeVisible(s);sliders.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,id,s));};
 attach(revMix,"reverbMix");attach(revRoom,"reverbRoom");attach(revDamp,"reverbDamping");attach(delayMix,"delayMix");attach(delayFeedback,"delayFeedback");attach(delayTime,"delayTime");
 for(auto*t:{&revOn,&delayOn,&syncOn}){t->setColour(juce::ToggleButton::textColourId,white);fxPage.addAndMakeVisible(*t);}
 buttons.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"reverbOn",revOn));buttons.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"delayOn",delayOn));buttons.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"delaySync",syncOn));
 division.addItemList({"1/1","1/2","1/4","1/8","1/8D","1/8T","1/16","1/16T"},1);fxPage.addAndMakeVisible(division);combos.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"delayDivision",division));
 bpm.setColour(juce::Label::textColourId,blue);bpm.setFont(juce::Font(juce::FontOptions(38,juce::Font::bold)));bpm.setJustificationType(juce::Justification::centred);syncPage.addAndMakeVisible(bpm);
 status.setText("TEMPO PROVIDED BY HOST",juce::dontSendNotification);status.setColour(juce::Label::textColourId,white);status.setJustificationType(juce::Justification::centred);syncPage.addAndMakeVisible(status);startTimerHz(10);
}
void VocalStudioProAudioProcessorEditor::style(juce::Slider&s){s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,70,20);s.setColour(juce::Slider::rotarySliderFillColourId,blue);s.setColour(juce::Slider::rotarySliderOutlineColourId,juce::Colour(0xff4a505b));s.setColour(juce::Slider::thumbColourId,white);s.setColour(juce::Slider::textBoxTextColourId,white);s.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);}
void VocalStudioProAudioProcessorEditor::paint(juce::Graphics&g){g.fillAll(bg);g.setColour(blue);g.fillRect(0,0,getWidth(),3);g.setColour(juce::Colour(0xff3a3f47));g.drawLine(0,57,(float)getWidth(),57,1);}
void VocalStudioProAudioProcessorEditor::resized(){
 title.setBounds(22,9,getWidth()-44,40);tabs.setBounds(12,65,getWidth()-24,getHeight()-78);
 auto p=pitchPage.getLocalBounds().reduced(24);note.setBounds(p.removeFromTop(145));key.setBounds(120,210,180,34);scale.setBounds(360,210,180,34);
 auto e=eqPage.getLocalBounds().reduced(8);int cw=e.getWidth()/8;for(int i=0;i<8;++i){auto c=e.removeFromLeft(cw);bandLabels[(size_t)i].setBounds(c.removeFromTop(28));frequency[(size_t)i].setBounds(c.removeFromTop(145));gain[(size_t)i].setBounds(c.removeFromTop(145));q[(size_t)i].setBounds(c.removeFromTop(145));}
 auto f=fxPage.getLocalBounds().reduced(18);revOn.setBounds(f.removeFromTop(32).removeFromLeft(150));delayOn.setBounds(f.removeFromTop(32).removeFromLeft(150));syncOn.setBounds(f.removeFromTop(32).removeFromLeft(180));division.setBounds(f.removeFromTop(38).removeFromLeft(180));
 int w=f.getWidth()/3;auto r=f.removeFromTop(190);revMix.setBounds(r.removeFromLeft(w).reduced(5));revRoom.setBounds(r.removeFromLeft(w).reduced(5));revDamp.setBounds(r.removeFromLeft(w).reduced(5));auto r2=f.removeFromTop(190);delayMix.setBounds(r2.removeFromLeft(w).reduced(5));delayFeedback.setBounds(r2.removeFromLeft(w).reduced(5));delayTime.setBounds(r2.removeFromLeft(w).reduced(5));
 bpm.setBounds(syncPage.getLocalBounds().withTrimmedTop(80).withHeight(180).reduced(25));status.setBounds(syncPage.getLocalBounds().withTrimmedTop(270).withHeight(50).reduced(25));
}
void VocalStudioProAudioProcessorEditor::timerCallback(){
 static const juce::StringArray names{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
 auto fmt=[&](int n){return n<0?juce::String("--"):names[n%12]+juce::String(n/12-1);};
 note.setText("PITCH TRACKER  ·  "+fmt(processor.getDetectedNote())+"  →  "+fmt(processor.getTargetNote()),juce::dontSendNotification);
 bpm.setText(juce::String(processor.getHostBpm(),1)+" BPM",juce::dontSendNotification);
}
