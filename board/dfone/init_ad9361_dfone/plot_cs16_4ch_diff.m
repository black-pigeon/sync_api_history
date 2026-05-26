
clc;
close all;
clear all;
% Plot 4-channel CS16 IQ data with per-channel time-difference.
% Layout per sample: CH0_I, CH0_Q, CH1_I, CH1_Q, CH2_I, CH2_Q, CH3_I, CH3_Q
filename = 'build/iq.cs16';
fid = fopen(filename, 'rb');
if fid < 0
    error('Failed to open file: %s', filename);
end

raw = fread(fid, inf, 'int16=>double');
fclose(fid);

frame = 8;
num_frames = floor(numel(raw) / frame);
if num_frames == 0
    error('File too small or empty: %s', filename);
end
raw = raw(1:frame * num_frames);
raw = reshape(raw, frame, num_frames);

ch0_i = raw(1, :);
ch0_q = raw(2, :);
ch1_i = raw(3, :);
ch1_q = raw(4, :);
ch2_i = raw(5, :);
ch2_q = raw(6, :);
ch3_i = raw(7, :);
ch3_q = raw(8, :);

ch0_i_d = diff(ch0_i);
ch1_i_d = diff(ch1_i);
ch2_i_d = diff(ch2_i);
ch3_i_d = diff(ch3_i);

ch0_q_d = diff(ch0_q);
ch1_q_d = diff(ch1_q);
ch2_q_d = diff(ch2_q);
ch3_q_d = diff(ch3_q);

t = 0:(numel(ch0_i) - 1);

figure('Name', 'I');
plot(ch0_i(1:1024));
hold on;
plot(ch1_i(1:1024));
hold on;
plot(ch2_i(1:1024));
hold on;
plot(ch3_i(1:1024));

title('CH0 I');
xlabel('Sample');
ylabel('Amplitude');
