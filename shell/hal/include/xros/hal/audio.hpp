#include <string>

namespace xros {
namespace hal {

class IAudioService {
public:
    virtual ~IAudioService() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() = 0;

    // Volume control
    virtual void setMasterVolume(float volume) = 0;
    virtual float getMasterVolume() const = 0;

    // Live Microphone Capture & Voice Activity Detection
    virtual bool startMicrophoneCapture() = 0;
    virtual void stopMicrophoneCapture() = 0;
    virtual bool isMicrophoneActive() const = 0;
    virtual bool pollVoiceText(std::string& outText) = 0;
    virtual float getMicAudioLevel() const = 0;
    // Voice AI Speech Synthesis (Text-To-Speech Voice Response)
    virtual void speakText(const std::string& text) = 0;
    virtual std::string getAudioDiagnosticString() const = 0;
};

} // namespace hal
} // namespace xros
