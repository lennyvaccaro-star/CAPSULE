// Rend l'interface dans un PNG (verification visuelle sans DAW)
#include <JuceHeader.h>
#include "PluginProcessor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    p->prepareToPlay (48000, 512);
    auto* cp = dynamic_cast<CapsuleProcessor*> (p.get());
    for (int i = 2; i + 1 < argc; i += 2)
        if (auto* prm = cp->apvts.getParameter (argv[i])) prm->setValueNotifyingHost (prm->convertTo0to1 (juce::String (argv[i + 1]).getFloatValue()));
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());

    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
    juce::File out (argc > 1 ? argv[1] : "/tmp/capsule.png");
    out.deleteFile();
    juce::FileOutputStream os (out);
    juce::PNGImageFormat().writeImageToStream (img, os);
    ed.reset();
    return 0;
}
