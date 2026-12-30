% Generate a modulated tone as a fixed test vector for the algorithm

sampleRate = 240e3;
toneDuration = 1;
toneFrequency = 6e3;
frequencyDeviation = 25e3;

time = 0:1/sampleRate:(toneDuration - (1/sampleRate));

x = exp(1i* (frequencyDeviation/toneFrequency) * sin(2*pi*toneFrequency*time));