% Octave script to read and analyze mono audio from a binary file
pkg load signal
close all;

% Sampling frequency in Hz
fs = 48000;

% Binary file reading
filename = "audio_buffer_1.bin";
fid = fopen(filename, "rb");
if fid == -1
    error("Could not open file %s", filename);
end
data = fread(fid, "int16");
fclose(fid);

% Normalize to [-1, 1] range
audio = double(data) / 32767;

% Calculate duration in seconds
num_samples = length(audio);
duration = num_samples / fs;
fprintf("Audio duration: %.2f seconds\n", duration);

% Time vector for plotting
t = (0:num_samples-1) / fs;

% Save as WAV file
output_wav = "audio_output.wav";
audiowrite(output_wav, audio, fs);
fprintf("WAV file saved as: %s\n", output_wav);

% -------------------------------
% Signal quality metrics
% RMS
rms_val = sqrt(mean(audio.^2));
fprintf("RMS level: %.4f\n", rms_val);

% Crest Factor
crest_factor = max(abs(audio)) / rms_val;
fprintf("Crest Factor: %.3f\n", crest_factor);
% -------------------------------

% Plot the signal
figure;
plot(t, audio);
title("Mono audio signal from binary file");
xlabel("Time [s]");
ylabel("Amplitude");

% FFT
N = length(audio);
f = (0:N-1)*(fs/N);
Y = abs(fft(audio));
figure;
plot(f(1:N/2), Y(1:N/2));
title("Frequency spectrum");
xlabel("Frequency [Hz]");
ylabel("Magnitude");

% Spectrogram
figure;
specgram(audio, 16384, fs, rectwin(16384));
title("Spectrogram with rectangular window");
xlabel("Time [s]");
ylabel("Frequency [Hz]");

% Play audio
%sound(audio, fs);
