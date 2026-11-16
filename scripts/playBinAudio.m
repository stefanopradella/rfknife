fsIQ = 240e3;
fsAudio = 48e3;

%% Read C++ float output
fid = fopen("demod.bin", "rb");
audio = fread(fid, Inf, "single");
fclose(fid);

%% Remove DC
% demod = demod - mean(demod);
% 
% %% Extract mono FM audio (L+R)
% % Broadcast FM audio is limited to about 15 kHz
% audio = lowpass(demod, 15e3, fsIQ);
% 
% %% 240 kHz -> 48 kHz
% audio = downsample(audio, 5);

% %% 50 us FM de-emphasis (Europe)
% tau = 50
% e-6;
% alpha = exp(-1 / (fsAudio * tau));
% 
% audio = filter(1-alpha, [1 -alpha], audio);

%% Play
soundsc(audio, fsAudio);