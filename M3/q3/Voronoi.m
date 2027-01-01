%% Nevada Gambling Loss Analysis - Weighted Voronoi Rehab Center Placement
% Places 10 rehabilitation centers using weighted k-means on county gambling
% losses, then visualizes with Voronoi tessellation.

clear; clc; close all;

%% --- County Data ---
county_names = {'Carson City','Churchill County','Clark County','Douglas County',...
    'Elko County','Esmeralda County','Eureka County','Humboldt County',...
    'Lander County','Lincoln County','Lyon County','Mineral County',...
    'Nye County','Pershing County','Storey County','Washoe County','White Pine County'};

county_lon = [-119.767, -118.344, -115.118, -119.618, -115.352, -117.634, ...
              -116.005, -118.148, -117.032, -114.887, -119.168, -118.399, ...
              -116.884, -118.396, -119.527, -119.641, -114.898];

county_lat = [39.164, 39.549, 36.215, 38.912, 41.142, 37.786, ...
              39.977, 41.409, 39.882, 37.659, 38.864, 38.514, ...
              38.050, 40.456, 39.389, 40.654, 39.426];

est_loss = [8565589, 4153481, 373759436, 10385300, 9561424, 41259, ...
            224893, 3059932, 1087186, 696844, 10976930, 581380, ...
            7511417, 934401, 945291, 92723314, 1627607];

%% --- Nevada State Boundary ---
boundary_lon = [-114.046555 -114.047134 -114.047728 -114.049893 -114.050154 -114.049862 -114.049834 -114.050091 -114.050120 -114.049903 -114.050423 -114.048473 -114.051109 -114.051670 -114.051785 -114.051728 -114.052472 -114.052689 -114.052718 -114.052685 -114.052701 -114.051927 -114.051927 -114.051800 -114.051800 -114.051974 -114.051974 -114.051822 -114.051749 -114.050600 -114.050583 -114.050578 -114.050562 -114.046488 -114.046403 -114.048515 -114.047106 -114.046838 -114.060302 -114.063021 -114.120193 -114.125796 -114.138202 -114.148774 -114.154130 -114.213690 -114.233289 -114.238799 -114.252651 -114.263146 -114.292663 -114.303614 -114.307235 -114.310857 -114.328777 -114.365835 -114.381446 -114.513256 -114.572031 -114.631716 -114.736165 -114.744857 -114.755618 -114.743576 -114.731296 -114.706130 -114.704211 -114.705611 -114.707710 -114.700308 -114.689407 -114.676707 -114.657506 -114.653406 -114.653806 -114.671147 -114.674981 -114.676733 -114.677643 -114.662125 -114.652005 -114.627137 -114.604314 -114.595931 -114.569238 -114.569569 -114.572747 -114.578524 -114.584300 -114.599120 -114.621956 -114.635469 -114.633544 -114.633013 -114.804249 -114.805030 -114.925381 -114.925480 -115.145813 -115.146788 -115.160068 -115.160599 -115.225273 -115.271342 -115.303743 -115.388866 -115.391535 -115.393996 -115.404537 -115.406079 -115.647202 -115.647683 -115.648029 -115.689302 -115.846080 -115.892975 -115.912858 -116.093601 -116.097216 -116.488233 -117.000895 -117.166187 -117.500909 -117.832726 -118.039849 -118.039798 -118.428581 -118.746598 -119.125982 -119.156863 -119.328498 -119.450623 -119.450612 -119.494022 -119.494183 -119.585437 -119.587066 -119.587679 -119.904315 -120.001014 -120.002461 -120.003402 -120.004504 -120.005746 -120.005743 -120.005414 -120.005413 -120.005320 -120.005318 -120.003117 -120.003116 -120.001319 -120.001319 -120.000502 -120.000607 -119.997291 -119.997175 -119.997234 -119.997124 -119.996183 -119.996182 -119.996155 -119.996155 -119.995926 -119.999231 -119.999232 -119.999358 -119.999866 -119.999168 -119.986678 -119.790087 -119.360177 -119.324182 -118.777228 -118.775869 -118.197189 -117.026222 -117.018294 -116.626770 -116.586937 -116.510452 -116.485823 -116.483094 -116.463528 -116.163931 -116.160833 -116.038602 -116.038570 -116.030754 -116.030758 -116.018960 -116.018945 -116.012219 -116.012212 -115.986880 -115.038256 -115.031783 -114.914187 -114.763825 -114.598267 -114.498259 -114.498243 -114.281854 -114.107428 -114.107259 -114.061763 -114.061774 -114.048257 -114.048246 -114.041723 -114.041107 -114.041152 -114.039882 -114.042145 -114.043803 -114.043831 -114.043505 -114.045281 -114.045577 -114.045518 -114.046555];

boundary_lat = [40.116931 39.906037 39.542742 38.677365 38.572920 38.547764 38.543784 38.404673 38.404536 38.148601 37.999961 37.809861 37.756276 37.746958 37.746249 37.745997 37.604776 37.517859 37.517264 37.502513 37.492014 37.370734 37.370459 37.293548 37.293044 37.284511 37.283848 37.090976 37.088434 37.000396 36.843141 36.800173 36.656259 36.473449 36.371873 36.289598 36.250591 36.194069 36.189363 36.186942 36.102228 36.077531 36.041284 36.027310 36.023862 36.015613 36.014289 36.014561 36.020193 36.025937 36.051118 36.066456 36.076544 36.083787 36.105501 36.133722 36.141665 36.151217 36.151610 36.142306 36.104367 36.098693 36.087166 35.983721 35.945157 35.878712 35.851984 35.848884 35.811885 35.700387 35.651412 35.640989 35.618289 35.610789 35.599490 35.520641 35.510564 35.499063 35.489742 35.444241 35.429165 35.409504 35.353584 35.325234 35.183480 35.163053 35.138725 35.128750 35.124999 35.121050 35.094678 35.028266 35.015644 35.002085 35.139689 35.140284 35.237039 35.237054 35.413182 35.413662 35.424129 35.424313 35.475907 35.512660 35.538207 35.605171 35.607271 35.609344 35.617605 35.618613 35.808995 35.809358 35.809629 35.842003 35.963596 35.999967 36.015359 36.155805 36.158346 36.459097 36.847694 36.970862 37.220282 37.464929 37.615245 37.615273 37.895613 38.124926 38.393170 38.414743 38.534648 38.619965 38.619964 38.649734 38.649852 38.713212 38.714345 38.714734 38.933324 38.999574 39.067489 39.112687 39.165599 39.225210 39.228664 39.313345 39.313848 39.316350 39.316479 39.445045 39.445113 39.722416 39.722420 39.779956 39.780779 40.071803 40.077245 40.091591 40.126363 40.262461 40.263532 40.321250 40.321838 40.499901 40.865899 40.867454 40.873101 41.183974 41.994540 41.995842 41.997544 41.994384 41.994278 41.992671 41.992692 41.996995 42.000252 41.999358 41.997750 41.997370 41.997096 41.996861 41.996885 41.996547 41.997555 41.997508 41.997460 41.997413 41.997399 41.997383 41.997762 41.997722 41.998048 41.998035 41.998534 41.996025 41.996008 41.999909 41.999909 41.994511 41.994599 41.994636 41.994264 41.993965 41.993831 41.993939 41.993797 41.993814 41.993721 41.993720 41.850573 41.850595 41.741991 40.999926 40.759205 40.758666 40.726292 40.506586 40.495801 40.494474 40.116931];

%% --- Weighted K-Means to Find 10 Optimal Centers ---
rng(42);
pts_lon = []; pts_lat = [];
N_samples = 30000;
total_loss = sum(est_loss);
for i = 1:length(county_names)
    n = max(1, round(N_samples * est_loss(i) / total_loss));
    pts_lon = [pts_lon; county_lon(i) + 0.35*randn(n,1)];
    pts_lat = [pts_lat; county_lat(i) + 0.25*randn(n,1)];
end

K = 10;
[~, centers] = kmeans([pts_lon, pts_lat], K, 'Replicates', 50);

fprintf('\n=== Recommended Rehabilitation Center Locations ===\n');
center_labels = {'A','B','C','D','E','F','G','H','I','J'};
for k = 1:K
    fprintf('Center %s: Lon = %.3f, Lat = %.3f\n', center_labels{k}, centers(k,1), centers(k,2));
end

%% --- Pastel region colors and dark center colors ---
region_cmap = [
    0.784 0.902 0.784;   % light green
    0.733 0.871 0.984;   % light blue
    1.000 0.878 0.698;   % light orange
    0.973 0.733 0.816;   % light pink
    0.882 0.745 0.906;   % light purple
    1.000 0.976 0.769;   % light yellow
    0.698 0.875 0.851;   % light teal
    1.000 0.800 0.737;   % light deep-orange
    0.863 0.933 0.784;   % light lime
    0.702 0.898 0.988;   % light cyan
];
center_cmap = [
    0.180 0.490 0.196;
    0.086 0.396 0.753;
    0.902 0.318 0.000;
    0.533 0.055 0.310;
    0.290 0.078 0.549;
    0.514 0.471 0.090;
    0.000 0.302 0.251;
    0.749 0.212 0.047;
    0.337 0.545 0.161;
    0.004 0.341 0.608;
];

%% --- Create Figure (light background) ---
bg_color = [0.863 0.910 0.941];   % light steel blue
fig = figure('Position', [100 100 1050 900], 'Color', [0.961 0.961 0.941]);
ax = axes('Parent', fig);
ax.Color = bg_color;  % <-- key: set axes background, not black
hold on;

%% --- Color Voronoi regions via dense grid + inpolygon ---
lon_vec = linspace(-121, -113, 600);
lat_vec = linspace(34.2, 42.5, 600);
[GLON, GLAT] = meshgrid(lon_vec, lat_vec);
grid_pts = [GLON(:), GLAT(:)];
in_nv = inpolygon(grid_pts(:,1), grid_pts(:,2), boundary_lon', boundary_lat');
grid_in = grid_pts(in_nv, :);

D = pdist2(grid_in, centers);
[~, assign] = min(D, [], 2);

for k = 1:K
    pts_k = grid_in(assign == k, :);
    if ~isempty(pts_k)
        scatter(pts_k(:,1), pts_k(:,2), 2, region_cmap(k,:), 'filled', ...
            'MarkerFaceAlpha', 0.88, 'MarkerEdgeAlpha', 0);
    end
end

%% --- Voronoi boundary lines ---
far = 12;
mirror_pts = [];
for k = 1:K
    for dx = [-far, far, 0, 0, far, -far]
        for dy = [0, 0, far, -far, far, -far]
            mirror_pts = [mirror_pts; centers(k,1)+dx, centers(k,2)+dy];
        end
    end
end
% Combine centers and mirror points into a single matrix
all_pts = [centers; mirror_pts];
[vx, vy] = voronoi(all_pts(:,1), all_pts(:,2));plot(vx, vy, '-', 'Color', [0.27 0.27 0.27 0.7], 'LineWidth', 1.0);

%% --- Mask area outside Nevada with background color ---
% patch() with NaN separator creates a compound polygon (outer box minus Nevada)
outer_x = [-122, -122, -112, -112, -122];
outer_y = [34,    43,   43,   34,   34];
patch([outer_x, NaN, fliplr(boundary_lon)], ...
      [outer_y, NaN, fliplr(boundary_lat)], ...
      bg_color, 'EdgeColor', 'none', 'FaceAlpha', 1.0);

%% --- Nevada border ---
plot(boundary_lon, boundary_lat, '-', 'Color', [0.1 0.1 0.1], 'LineWidth', 2.5);

%% --- County bubbles (size + color = loss) ---
loss_norm = (est_loss - min(est_loss)) / (max(est_loss) - min(est_loss));
bubble_sizes = 25 + 550 * loss_norm.^0.35;
scatter(county_lon, county_lat, bubble_sizes, log10(est_loss), ...
    'filled', 'MarkerEdgeColor', [0.13 0.13 0.13], 'LineWidth', 0.9);
colormap(ax, hot);
cb = colorbar(ax, 'Location', 'eastoutside');
cb.Label.String = 'log_{10}(Est. Annual Gambling Loss, USD)';
cb.Label.FontSize = 10;

%% --- County labels ---
short_names = strrep(county_names, ' County', '');
for i = 1:length(county_names)
    text(county_lon(i), county_lat(i)+0.18, short_names{i}, ...
        'FontSize', 6.5, 'HorizontalAlignment', 'center', ...
        'Color', [0.08 0.08 0.08], 'BackgroundColor', [1 1 1 0.6]);
end

%% --- Rehab center stars ---
for k = 1:K
    scatter(centers(k,1), centers(k,2), 320, center_cmap(k,:), ...
        'p', 'filled', 'MarkerEdgeColor', 'k', 'LineWidth', 1.1);
    text(centers(k,1), centers(k,2)-0.30, ['Center ' center_labels{k}], ...
        'FontSize', 8, 'FontWeight', 'bold', 'HorizontalAlignment', 'center', ...
        'Color', center_cmap(k,:), 'BackgroundColor', [1 1 1 0.9], ...
        'EdgeColor', center_cmap(k,:), 'Margin', 2.2);
end

%% --- Axes formatting ---
xlim([-121.3 -113.0]);
ylim([34.2 42.8]);
xlabel('Longitude', 'FontSize', 11);
ylabel('Latitude',  'FontSize', 11);
title({'Nevada Gambling Loss — 10 Optimal Rehabilitation Center Locations', ...
       '(Loss-Weighted Voronoi  |  Weight \propto Estimated Annual Gambling Loss per County)'}, ...
       'FontSize', 12.5, 'FontWeight', 'bold');
grid on;
ax.GridAlpha = 0.18; ax.GridColor = [0.47 0.47 0.47];
ax.GridLineStyle = '--';
box on;

%% --- Legend ---
h1 = scatter(nan, nan, 100, [0.6 0.6 0.6], 'o', 'filled', 'MarkerEdgeColor', [0.2 0.2 0.2]);
h2 = scatter(nan, nan, 280, [0.3 0.3 0.3], 'p', 'filled', 'MarkerEdgeColor', 'k');
h3 = plot(nan, nan, '-', 'Color', [0.4 0.4 0.4], 'LineWidth', 1.2);
legend([h1 h2 h3], {'County centroid (size \propto loss)', ...
    'Recommended rehab center (\bigstar)', 'Voronoi service boundary'}, ...
    'Location', 'southwest', 'FontSize', 8.5, 'Color', 'white');

hold off;

%% --- Save ---
print(fig, 'rehab_voronoi_10.png', '-dpng', '-r150');
fprintf('\nFigure saved as rehab_voronoi_10.png\n');