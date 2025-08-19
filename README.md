# MANET Routing Protocol Performance Analysis  

This project analyzes the performance of three MANET routing protocols — **AODV, DSR, and DSDV** — using **NS-3 for simulation** and **MATLAB for result analysis & visualization**.  

---

## 📌 Introduction  

Mobile Ad-hoc Networks (MANETs) are decentralized, self-configuring wireless networks without fixed infrastructure.  
Routing protocols play a critical role in ensuring efficient communication in these dynamic networks.  

This project evaluates three widely used protocols:  

1. **AODV (Ad-hoc On-demand Distance Vector)** – Reactive  
2. **DSR (Dynamic Source Routing)** – Reactive  
3. **DSDV (Destination-Sequenced Distance Vector)** – Proactive  

---

## ⚙️ Features  

- Simulation of MANET environment in **NS-3**  
- Mobility and traffic model setup  
- Export of simulation results to **CSV**  
- Analysis in MATLAB with metrics:  
  - Throughput  
  - Packet Delivery Ratio (PDR)  
  - End-to-End Delay  
  - Routing Overhead  
- Plots and comparison graphs for each metric  
- Calculation of **average performance** across protocols  

---

## 🚀 How to Run  

### 🔹 NS-3 Simulation  

1. Navigate to your NS-3 directory:  
   
   cd ~/ns3/ns-3.xx/

2. Place the C++ file in scratch/ directory:

   cp path/to/manet-routing.cc scratch/

3. Build and run the simulation:

   ./waf --run scratch/manet-routing

4.The output will be stored in .csv files.

### 🔹 MATLAB Analysis
1. Open analysis.m in MATLAB or Octave.
2. Update CSV file paths in the script.
3. Run the script to generate:
   a.Throughput Comparison Graph
   b.End-to-End Delay Graph
   c.Routing Overhead Graph
   d.PDR Graph
4.Average values for each metric will be printed in the console.

### 📊 Example Results
1. AODV: High PDR, moderate overhead, balanced performance
2. DSDV: Low delay but high control overhead
3. DSR: Variable performance, efficient in static/small networks
