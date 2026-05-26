clc;
close all;
clear all;
% Plot 8-channel CS16 IQ data.
% Layout per sample: CH0_I, CH0_Q, ... , CH7_I, CH7_Q
% filename = 'build/iq.cs16';
% filename = 'build/iq_a_a.cs16';
filename = 'build/iq_b2c.cs16';


fid = fopen(filename, 'rb');
if fid < 0
    error('Failed to open file: %s', filename);
end

raw = fread(fid, inf, 'int16=>double');
fclose(fid);

frame = 16;
num_frames = floor(numel(raw) / frame);
if num_frames == 0
    error('File too small or empty: %s', filename);
end
raw = raw(1:frame * num_frames);
raw = reshape(raw, frame, num_frames);

ch_i = raw(1:2:end, :);
ch_q = raw(2:2:end, :);
ch_c = ch_i + 1i * ch_q;


filename = 'build/iq_a2a.cs16';

fid = fopen(filename, 'rb');
if fid < 0
    error('Failed to open file: %s', filename);
end

raw = fread(fid, inf, 'int16=>double');
fclose(fid);

frame = 16;
num_frames = floor(numel(raw) / frame);
if num_frames == 0
    error('File too small or empty: %s', filename);
end
raw = raw(1:frame * num_frames);
raw = reshape(raw, frame, num_frames);

ch_i_a2a = raw(1:2:end, :);
ch_q_a2a = raw(2:2:end, :);
ch_c_a2a = ch_i_a2a + 1i * ch_q_a2a;

% samples_to_plot = min(1024, num_frames);

samples_to_plot = num_frames;

figure('Name', 'B2C (8ch)');
hold on;
% channel_ids = [1 3 5 7]; % CH numbers (0-based)
channel_ids = [1 2 3 4 5 6 7 8]; % CH numbers (0-based)
channel_labels = arrayfun(@(x) sprintf('CH%d', x), channel_ids, 'UniformOutput', false);

channels = channel_ids ; % MATLAB indices
h_i = gobjects(1, numel(channels));
for k = 1:numel(channels)
    ch = channels(k);
    % subplot(4, 2, ch);
    h_i(k) = plot(ch_i(ch, 1:samples_to_plot), ...
        'DisplayName', sprintf('CH%d', channel_ids(k)));
    % title(sprintf('CH%d I', ch - 1));
    % xlabel('Sample');
    % ylabel('Amplitude');
end
legend(h_i, 'Location', 'bestoutside');

figure('Name', 'A2A(8ch)');
hold on;
h_q = gobjects(1, numel(channels));
for k = 1:numel(channels)
    ch = channels(k);
    % subplot(4, 2, ch);
    h_q(k) = plot(ch_i_a2a(ch, 1:samples_to_plot), ...
        'DisplayName', sprintf('CH%d', channel_ids(k)));
    % title(sprintf('CH%d Q', ch - 1));
    % xlabel('Sample');
    % ylabel('Amplitude');
end
legend(h_q, 'Location', 'bestoutside');

figure('Name', 'Phase diff vs CH1 (segmented) B_C');
hold on;
segment_len = 1024;
num_segments = floor(samples_to_plot / segment_len);
seg_samples = segment_len * num_segments;
line_styles = {'-', '--', ':', '-.'};
markers = {'o', 's', 'd', '^', 'v', '>', '<', 'x'};
ref_idx = channels(1);
ref_sig = ch_c(ref_idx, 1:seg_samples);
ref_sig = reshape(ref_sig, segment_len, num_segments);
h_p = gobjects(1, numel(channels)/2);
b2c_phase = zeros(numel(channels), num_segments);
for k = 1:numel(channels)
    ch = channels(k);
    sig = ch_c(ch, 1:seg_samples);
    sig = reshape(sig, segment_len, num_segments);
    rel_phase = angle(mean(sig .* conj(ref_sig), 1));
    b2c_phase(k,:) = rel_phase;
    style = line_styles{mod(k - 1, numel(line_styles)) + 1};
    marker = markers{mod(k - 1, numel(markers)) + 1};
    h_p(k) = plot(rel_phase * 180 / pi, ...
        'LineStyle', style, ...
        'Marker', marker, ...
        'MarkerIndices', 1:max(1, floor(num_segments / 20)):num_segments, ...
        'DisplayName', sprintf('CH%d-CH%d', channel_ids(k), channel_ids(1)));
end
legend(h_p, 'Location', 'bestoutside');



figure('Name', 'Phase diff vs CH1 (segmented) A_A');
hold on;
segment_len = 1024;
num_segments = floor(samples_to_plot / segment_len);
seg_samples = segment_len * num_segments;
line_styles = {'-', '--', ':', '-.'};
markers = {'o', 's', 'd', '^', 'v', '>', '<', 'x'};
ref_idx = channels(1);
ref_sig = ch_c_a2a(ref_idx, 1:seg_samples);
ref_sig = reshape(ref_sig, segment_len, num_segments);
h_p = gobjects(1, numel(channels));
a2a_phase = zeros(numel(channels), num_segments);
for k = 1:numel(channels)
    ch = channels(k);
    sig = ch_c_a2a(ch, 1:seg_samples);
    sig = reshape(sig, segment_len, num_segments);
    rel_phase = angle(mean(sig .* conj(ref_sig), 1));
    a2a_phase(k,:) = rel_phase;
    style = line_styles{mod(k - 1, numel(line_styles)) + 1};
    marker = markers{mod(k - 1, numel(markers)) + 1};
    h_p(k) = plot(rel_phase * 180 / pi, ...
        'LineStyle', style, ...
        'Marker', marker, ...
        'MarkerIndices', 1:max(1, floor(num_segments / 20)):num_segments, ...
        'DisplayName', sprintf('CH%d-CH%d', channel_ids(k), channel_ids(1)));
end
legend(h_p, 'Location', 'bestoutside');

% Phase difference between B2C and A2A for selected channels.
sel_ids = [1 2 3 4 5 6 7 8];
sel_idx = find(ismember(channel_ids, sel_ids));
if ~isempty(sel_idx)
    figure('Name', 'Phase diff (B2C - A2A) CH1/3/5/7');
    hold on;
    h_d = gobjects(1, numel(sel_idx));
    for n = 1:numel(sel_idx)
        k = sel_idx(n);
        diff_phase = angle(exp(1i * (a2a_phase(k, :) - b2c_phase(k, :))));
        style = line_styles{mod(n - 1, numel(line_styles)) + 1};
        marker = markers{mod(n - 1, numel(markers)) + 1};
        h_d(n) = plot(diff_phase * 180 / pi, ...
            'LineStyle', style, ...
            'Marker', marker, ...
            'MarkerIndices', 1:max(1, floor(num_segments / 20)):num_segments, ...
            'DisplayName', sprintf('CH%d', channel_ids(k)));
    end
    legend(h_d, 'Location', 'bestoutside');
end

% start_idx = 47000;
% end_idx = 56000;
% if start_idx > end_idx
%     error('Not enough samples for correlation window.');
% end
% src_c = ch_c_a2a(:, start_idx:end_idx);

phi_corr_internal = zeros(numel(channels),1);
fprintf('-------internal--------\n');
src_c = ch_c;
ref_idx = 1;
for k = 1:numel(channel_ids)
    C = mean(src_c(k, :) .* conj(src_c(ref_idx, :)));
    phi_corr = angle(C);
    phi_corr_internal(k) = phi_corr * 180 / pi;
    fprintf('CH%d-CH%d corr phase = %.2f \n', ...
        channel_ids(k), channel_ids(ref_idx), phi_corr * 180 / pi);
end

phi_corr_external = zeros(numel(channels),1);
fprintf('-------external--------\n');
src_c = ch_c_a2a;
ref_idx = 1;
for k = 1:numel(channel_ids)
    C = mean(src_c(k, :) .* conj(src_c(ref_idx, :)));
    phi_corr = angle(C);
    phi_corr_external(k) = phi_corr * 180 / pi;
    fprintf('CH%d-CH%d corr phase = %.2f \n', ...
        channel_ids(k), channel_ids(ref_idx), phi_corr * 180 / pi);
end
switch_phase_diff = phi_corr_external-phi_corr_internal;
fprintf('-------internal-external phase diff--------\n');
for k = 1:8
    fprintf('CH%d-CH%d corr phase_diff = %.2f \n', ...
        channel_ids(k), channel_ids(k), (phi_corr_external(k)-phi_corr_internal(k)));
end

switch_phase_diff_fixed = floor(switch_phase_diff/180*8192);