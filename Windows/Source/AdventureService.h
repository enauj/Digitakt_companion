#pragma once
#include "AdventureRules.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <deque>

namespace copperwild
{
juce::var saveStats(const Stats&);
bool readStats(const juce::var&,Stats&);
juce::var saveContext(const Context&,const juce::String& profileId);
bool readContext(const juce::var&,Context&);
int firstTraceSource(const juce::var& profile,int item);

// Entirely off the audio thread. One instance per standalone; injectable root in tests.
class Service final : private juce::Thread
{
public:
    explicit Service(juce::File root);
    ~Service() override;
    static juce::File defaultRoot();
    static std::shared_ptr<Service> sharedDefault();
    bool enabled() const {return ready.load()&&tracking.load();}
    bool reducedMotion() const {return still.load();}
    void setEnabled(bool);
    void setReducedMotion(bool);
    void equip(int slot,int item);
    void cycleEquipment(int slot,int direction=1);
    void selectClass(int);
    void selectRegion(int);
    void saveCharacter(const juce::String& name);
    void newCharacter(const juce::String& name);
    void restoreCharacter(const juce::File&);
    void exportCharacter(const juce::File&);
    void importCharacter(const juce::File&);
    void acknowledgeIntro(const juce::String& characterId);
    void acknowledgeFinding(const juce::String& characterId,const juce::String& entryId);
    void resolveFirstTrace(const juce::String& characterId,int approach);
    juce::var prepareTake(const juce::String& id,const juce::File& folder);
    juce::var takeContext() const;
    bool waitUntilReady(int milliseconds=250){return initialized.wait(milliseconds)&&ready.load();}
    // Called before capture starts, never from processBlock. Failure affects game only.
    void registerTake(const juce::String& id,const juce::File& folder);
    void completed(){notify();}
    juce::var snapshot() const;
    juce::String status() const;
    uint64_t revision() const {return viewRevision.load();}
    bool waitForIdle(int milliseconds=5000);
private:
    void run() override;
    bool load(juce::var&);
    bool store(const juce::var&);
    bool process(const juce::File&,juce::var&);
    void publish(const juce::var&,const juce::String&);
    struct Command {int kind=0,slot=0,item=0;juce::String text;};
    void enqueue(int,const juce::String&);
    bool characterCommand(const Command&,juce::var&,juce::String&);
    bool narrativeCommand(const Command&,juce::var&,juce::String&);
    void refreshLibrary();
    juce::File directory;
    juce::InterProcessLock fileLock;
    mutable juce::CriticalSection mutex;
    juce::var view;
    juce::String message;
    std::deque<Command> commands;
    std::deque<std::pair<juce::String,juce::File>> registrations;
    std::atomic<bool> tracking {true},still {true},busy {true};
    std::atomic<unsigned> submitted {0},finished {0};
    std::atomic<uint64_t> viewRevision {0};
    std::atomic<bool> ready {false};
    juce::WaitableEvent initialized {true};
    juce::var library {juce::Array<juce::var>()}; // Worker-owned cache.
    juce::int64 libraryStamp=-1;
};
}
