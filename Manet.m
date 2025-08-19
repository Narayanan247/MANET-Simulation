% MATLAB Code to Analyze AODV, DSDV, and DSR Simulation Results
clear;
clc;
close all;

% Load CSV files
aodv_data = readtable('/Users/ravivarman/ns3/ns-3-allinone/ns-3.43/manet-routing.output_aodvlast.csv');
dsdv_data = readtable('/Users/ravivarman/ns3/ns-3-allinone/ns-3.43/manet-routing.output_dsdvlast.csv');
dsr_data  = readtable('/Users/ravivarman/ns3/ns-3-allinone/ns-3.43/manet-routing.output_dsrlast.csv');

% Extract relevant columns for AODV
aodv_time            = aodv_data{100:1:end, 1}; % SimulationSecond
aodv_receive_rate    = aodv_data{100:1:end, 2}; % ReceiveRate (kbps)
aodv_packets_received= aodv_data{100:1:end, 3}; % PacketsReceived
aodv_delay           = aodv_data{100:1:end, 7}; % EndToEndDelay (s)
aodv_overhead        = aodv_data{100:1:end, 8}; % RoutingOverhead (bytes)
aodv_pdr             = aodv_data{100:1:end, 9}; % PacketDeliveryRatio

% Extract relevant columns for DSDV
dsdv_time            = dsdv_data{100:1:end, 1};
dsdv_receive_rate    = dsdv_data{100:1:end, 2};
dsdv_packets_received= dsdv_data{100:1:end, 3};
dsdv_delay           = dsdv_data{100:1:end, 7};
dsdv_overhead        = dsdv_data{100:1:end, 8};
dsdv_pdr             = dsdv_data{100:1:end, 9};

% Extract relevant columns for DSR
dsr_time             = dsr_data{100:1:end, 1};
dsr_receive_rate     = dsr_data{100:1:end, 2};
dsr_packets_received = dsr_data{100:1:end, 3};
dsr_delay            = dsr_data{100:1:end, 7};
dsr_overhead         = dsr_data{100:1:end, 8};
dsr_pdr              = dsr_data{100:1:end, 9};

% Plot Throughput
figure;
plot(aodv_time, aodv_receive_rate, 'r', 'LineWidth', 2); hold on;
plot(dsdv_time, dsdv_receive_rate, 'g', 'LineWidth', 2);
plot(dsr_time, dsr_receive_rate, 'b', 'LineWidth', 2);
xlabel('Simulation Time (s)');
ylabel('Throughput (kbps)');
title('Throughput Comparison');
legend('AODV', 'DSDV', 'DSR');
grid on;

% Plot End-to-End Delay
figure;
plot(aodv_time, aodv_delay, 'r', 'LineWidth', 2); hold on;
plot(dsdv_time, dsdv_delay, 'g', 'LineWidth', 2);
plot(dsr_time, dsr_delay, 'b', 'LineWidth', 2);
xlabel('Simulation Time (s)');
ylabel('End-to-End Delay (s)');
title('End-to-End Delay Comparison');
legend('AODV', 'DSDV', 'DSR');
grid on;

% Plot Routing Overhead
figure;
plot(aodv_time, aodv_overhead, 'r', 'LineWidth', 2); hold on;
plot(dsdv_time, dsdv_overhead, 'g', 'LineWidth', 2);
plot(dsr_time, dsr_overhead, 'b', 'LineWidth', 2);
xlabel('Simulation Time (s)');
ylabel('Routing Overhead (bytes)');
title('Routing Overhead Comparison');
legend('AODV', 'DSDV', 'DSR');
grid on;

% Plot Packet Delivery Ratio (PDR)
figure;
plot(aodv_time, aodv_pdr, 'r', 'LineWidth', 2); hold on;
plot(dsdv_time, dsdv_pdr, 'g', 'LineWidth', 2);
plot(dsr_time, dsr_pdr, 'b', 'LineWidth', 2);
xlabel('Simulation Time (s)');
ylabel('Packet Delivery Ratio');
title('Packet Delivery Ratio Comparison');
legend('AODV', 'DSDV', 'DSR');
grid on;

% Calculate and Display Average Metrics
fprintf('Average Throughput (kbps):\n');
fprintf('AODV: %.2f\n', mean(aodv_receive_rate(aodv_receive_rate > 0)));
fprintf('DSDV: %.2f\n', mean(dsdv_receive_rate(dsdv_receive_rate > 0)));
fprintf('DSR: %.2f\n\n', mean(dsr_receive_rate(dsr_receive_rate > 0)));

fprintf('Average End-to-End Delay (s):\n');
fprintf('AODV: %.4f\n', mean(aodv_delay(aodv_delay > 0)));
fprintf('DSDV: %.4f\n', mean(dsdv_delay(dsdv_delay > 0)));
fprintf('DSR: %.4f\n\n', mean(dsr_delay(dsr_delay > 0)));

fprintf('Average Routing Overhead (bytes):\n');
fprintf('AODV: %.2f\n', mean(aodv_overhead(aodv_overhead > 0)));
fprintf('DSDV: %.2f\n', mean(dsdv_overhead(dsdv_overhead > 0)));
fprintf('DSR: %.2f\n\n', mean(dsr_overhead(dsr_overhead > 0)));

fprintf('Average Packet Delivery Ratio:\n');
fprintf('AODV: %.4f\n', mean(aodv_pdr(aodv_pdr > 0)));
fprintf('DSDV: %.4f\n', mean(dsdv_pdr(dsdv_pdr > 0)));
fprintf('DSR: %.4f\n\n', mean(dsr_pdr(dsr_pdr > 0)));
