Fs = 240e3;

load("iq.mat")

Hd = untitled;

% Make sure IQ is a column vector
iq = iqdata(:);

% RF/channel filtering
filtIQ = iq;

% FM discriminator
phaseDiff = filtIQ(2:end) .* conj(filtIQ(1:end-1));
demodSignal = angle(phaseDiff);

% Remove residual carrier frequency offset
demodSignal = demodSignal - mean(demodSignal);

% Low-pass mono FM audio to ~15 kHz
demodSignal = lowpass(demodSignal, 15e3, Fs);

% Convert to a standard audio sampling frequency
FsAudio = 48e3;
audioSamples = resample(demodSignal, FsAudio, Fs);

% Normalize before playback
audioSamples = audioSamples ./ max(abs(audioSamples));

sound(audioSamples, FsAudio)