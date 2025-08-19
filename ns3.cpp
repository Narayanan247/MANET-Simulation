#include "ns3/aodv-module.h"
#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/dsdv-module.h"
#include "ns3/dsr-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/network-module.h"
#include "ns3/olsr-module.h"
#include "ns3/yans-wifi-helper.h"
#include <fstream>
#include <iostream>
#include <map>

using namespace ns3;
using namespace dsr;

NS_LOG_COMPONENT_DEFINE("manet-routing-compare");

// Structure to store packet information
struct PacketInfo {
    Time sendTime;
    uint32_t packetId;
};

// Global variables to track packets and control packets
std::map<uint32_t, Time> packetSendTimes; // Map packet ID to send time
uint32_t totalControlBytes = 0;           // Total size of control packets (RREQ, RREP, RERR)

// Function to trace DSR control packets
void TraceDsrControlPackets(Ptr<const Packet> packet)
{
    // Check if the packet is a DSR control packet (RREQ, RREP, RERR)
    if (packet->GetSize() > 0) // Adjust this condition based on DSR control packet size
    {
        totalControlBytes += packet->GetSize();
    }
}

class RoutingExperiment
{
public:
    RoutingExperiment();
    void Run();
    void CommandSetup(int argc, char** argv);
    Ptr<Socket> SetupPacketReceive(Ipv4Address addr, Ptr<Node> node);
    void ReceivePacket(Ptr<Socket> socket);
    void PacketSent(Ptr<const Packet> packet); // Method to track packets sent
    void LogMetrics();

private:
    uint32_t port{9};
    uint32_t bytesTotal{0};
    uint32_t packetsReceived{0};
    uint32_t packetsSent{0};        // Track packets sent
    double totalDelay{0.0};         // Track total delay
    uint32_t totalRoutingOverhead{0}; // Track routing overhead

    std::string m_CSVfileName{"manet-routing.output.csv"};
    int m_nSinks{10};
    std::string m_protocolName{"DSDV"};
    double m_txp{7.5};
    bool m_traceMobility{false};
    bool m_flowMonitor{true}; // Enable FlowMonitor by default

    Ptr<FlowMonitor> flowmon;       // FlowMonitor object
    FlowMonitorHelper flowmonHelper; // FlowMonitor helper
    NodeContainer adhocNodes;       // Add this line
};

RoutingExperiment::RoutingExperiment()
{
}

static inline std::string
PrintReceivedPacket(Ptr<Socket> socket, Ptr<Packet> packet, Address senderAddress)
{
    std::ostringstream oss;
    oss << Simulator::Now().GetSeconds() << " " << socket->GetNode()->GetId();

    if (InetSocketAddress::IsMatchingType(senderAddress))
    {
        InetSocketAddress addr = InetSocketAddress::ConvertFrom(senderAddress);
        oss << " received one packet from " << addr.GetIpv4();
    }
    else
    {
    }

    oss << " received one packet!";
    return oss.str();
}

void
RoutingExperiment::ReceivePacket(Ptr<Socket> socket)
{
    Ptr<Packet> packet;
    Address senderAddress;

    while ((packet = socket->RecvFrom(senderAddress)))
    {
        bytesTotal += packet->GetSize();
        packetsReceived += 1;

        // Extract packet ID from the packet (assuming it's stored in the packet)
        uint32_t packetId = packet->GetUid();

        // Calculate end-to-end delay for DSR
        if (m_protocolName == "DSR")
        {
            auto it = packetSendTimes.find(packetId);
            if (it != packetSendTimes.end())
            {
                Time now = Simulator::Now();
                Time sendTime = it->second;
                double delay = (now - sendTime).GetSeconds();
                totalDelay += delay;
                packetSendTimes.erase(it); // Remove the entry to save memory
            }
        }

        NS_LOG_UNCOND(PrintReceivedPacket(socket, packet, senderAddress));
    }
}

void
RoutingExperiment::PacketSent(Ptr<const Packet> packet)
{
    if (m_protocolName == "DSR")
    {
        packetsSent += 1;
        // Store the send time of the packet
        uint32_t packetId = packet->GetUid();
        packetSendTimes[packetId] = Simulator::Now();
    }
}

void
RoutingExperiment::LogMetrics()
{
    // Calculate throughput and basic metrics
    double kbs = (bytesTotal * 8.0) / 1000;
    bytesTotal = 0; // Reset for the next interval

    // Calculate advanced metrics (end-to-end delay, routing overhead, packet delivery ratio)
    double endToEndDelay = 0.0;
    double packetDeliveryRatio = 0.0;

    if (m_protocolName == "DSR")
    {
        // Custom calculation for DSR
        if (packetsReceived > 0)
        {
            endToEndDelay = totalDelay / packetsReceived;
        }
        if (packetsSent > 0)
        {
            packetDeliveryRatio = (double)packetsReceived / packetsSent;
        }
        // Manually calculate routing overhead for DSR
        totalRoutingOverhead = totalControlBytes;
    }
    else
    {
        // Use FlowMonitor for other protocols
        Ptr<Ipv4FlowClassifier> classifier =
            DynamicCast<Ipv4FlowClassifier>(flowmonHelper.GetClassifier());

        std::map<FlowId, FlowMonitor::FlowStats> stats = flowmon->GetFlowStats();
        double totalDelayFlow = 0.0;
        uint32_t totalPacketsReceivedFlow = 0;
        uint32_t totalPacketsSentFlow = 0;
        uint32_t totalRoutingOverheadFlow = 0;

        for (const auto& i : stats)
        {
            totalDelayFlow += i.second.delaySum.GetSeconds();
            totalPacketsReceivedFlow += i.second.rxPackets;
            totalPacketsSentFlow += i.second.txPackets;
            totalRoutingOverheadFlow += i.second.txBytes - i.second.rxBytes;
        }

        endToEndDelay = (totalPacketsReceivedFlow > 0) ?
            (totalDelayFlow / totalPacketsReceivedFlow) : 0.0;

        packetDeliveryRatio = (totalPacketsSentFlow > 0) ?
            ((double)totalPacketsReceivedFlow / totalPacketsSentFlow) : 0.0;

        totalRoutingOverhead = totalRoutingOverheadFlow;
    }

    // Log all metrics to the CSV file in a single row
    std::ofstream out(m_CSVfileName, std::ios::app);
    out << (Simulator::Now()).GetSeconds() << ","
        << kbs << ","                  // ReceiveRate
        << packetsReceived << ","      // PacketsReceived
        << m_nSinks << ","             // NumberOfSinks
        << m_protocolName << ","       // RoutingProtocol
        << m_txp << ","                // TransmissionPower
        << endToEndDelay << ","        // EndToEndDelay
        << totalRoutingOverhead << "," // RoutingOverhead
        << packetDeliveryRatio << std::endl; // PacketDeliveryRatio
    out.close();

    // Reset packet count for the next interval
    packetsReceived = 0;
    packetsSent = 0;
    totalDelay = 0.0;
    totalRoutingOverhead = 0;

    // Schedule the next metrics logging
    Simulator::Schedule(Seconds(1.0), &RoutingExperiment::LogMetrics, this);
}

Ptr<Socket>
RoutingExperiment::SetupPacketReceive(Ipv4Address addr, Ptr<Node> node)
{
    TypeId tid = TypeId::LookupByName("ns3::UdpSocketFactory");
    Ptr<Socket> sink = Socket::CreateSocket(node, tid);
    InetSocketAddress local = InetSocketAddress(addr, port);
    sink->Bind(local);
    sink->SetRecvCallback(MakeCallback(&RoutingExperiment::ReceivePacket, this));
    return sink;
}

void
RoutingExperiment::CommandSetup(int argc, char** argv)
{
    CommandLine cmd(__FILE__);
    cmd.AddValue("CSVfileName", "The name of the CSV output file name", m_CSVfileName);
    cmd.AddValue("traceMobility", "Enable mobility tracing", m_traceMobility);
    cmd.AddValue("protocol", "Routing protocol (OLSR, AODV, DSDV, DSR)", m_protocolName);
    cmd.AddValue("flowMonitor", "Enable FlowMonitor", m_flowMonitor);
    cmd.Parse(argc, argv);

    std::vector<std::string> allowedProtocols{"OLSR", "AODV", "DSDV", "DSR"};
    if (std::find(std::begin(allowedProtocols), std::end(allowedProtocols), m_protocolName) == std::end(allowedProtocols))
    {
        NS_FATAL_ERROR("No such protocol:" << m_protocolName);
    }
}

int
main(int argc, char* argv[])
{
    RoutingExperiment experiment;
    experiment.CommandSetup(argc, argv);
    experiment.Run();
    return 0;
}

void
RoutingExperiment::Run()
{
    Packet::EnablePrinting();

    // Blank out the last output file and write the column headers
    std::ofstream out(m_CSVfileName);
    out << "SimulationSecond,"
        << "ReceiveRate,"
        << "PacketsReceived,"
        << "NumberOfSinks,"
        << "RoutingProtocol,"
        << "TransmissionPower,"
        << "EndToEndDelay,"
        << "RoutingOverhead,"
        << "PacketDeliveryRatio" << std::endl;
    out.close();

    int nWifis = 50;
    double TotalTime = 200.0;
    std::string rate("2048bps");
    std::string phyMode("DsssRate11Mbps");
    std::string tr_name("manet-routing-compare");
    int nodeSpeed = 20; // in m/s
    int nodePause = 0;  // in s

    Config::SetDefault("ns3::OnOffApplication::PacketSize", StringValue("64"));
    Config::SetDefault("ns3::OnOffApplication::DataRate", StringValue(rate));
    // Set Non-unicastMode rate to unicast mode
    Config::SetDefault("ns3::WifiRemoteStationManager::NonUnicastMode", StringValue(phyMode));

    adhocNodes.Create(nWifis);

    // Setting up wifi phy and channel using helpers
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211b);

    YansWifiPhyHelper wifiPhy;
    YansWifiChannelHelper wifiChannel;
    wifiChannel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    wifiChannel.AddPropagationLoss("ns3::FriisPropagationLossModel");
    wifiPhy.SetChannel(wifiChannel.Create());

    // Add a mac and disable rate control
    WifiMacHelper wifiMac;
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode", StringValue(phyMode),
                                 "ControlMode", StringValue(phyMode));
    wifiPhy.Set("TxPowerStart", DoubleValue(m_txp));
    wifiPhy.Set("TxPowerEnd", DoubleValue(m_txp));
    wifiMac.SetType("ns3::AdhocWifiMac");

    NetDeviceContainer adhocDevices = wifi.Install(wifiPhy, wifiMac, adhocNodes);

    MobilityHelper mobilityAdhoc;
    int64_t streamIndex = 0; // Used to get consistent mobility across scenarios

    ObjectFactory pos;
    pos.SetTypeId("ns3::RandomRectanglePositionAllocator");
    pos.Set("X", StringValue("ns3::UniformRandomVariable[Min=0.0|Max=300.0]"));
    pos.Set("Y", StringValue("ns3::UniformRandomVariable[Min=0.0|Max=1500.0]"));
    Ptr<PositionAllocator> taPositionAlloc = pos.Create()->GetObject<PositionAllocator>();
    streamIndex += taPositionAlloc->AssignStreams(streamIndex);

    std::stringstream ssSpeed;
    ssSpeed << "ns3::UniformRandomVariable[Min=0.0|Max=" << nodeSpeed << "]";
    std::stringstream ssPause;
    ssPause << "ns3::ConstantRandomVariable[Constant=" << nodePause << "]";

    mobilityAdhoc.SetMobilityModel("ns3::RandomWaypointMobilityModel",
                                   "Speed", StringValue(ssSpeed.str()),
                                   "Pause", StringValue(ssPause.str()),
                                   "PositionAllocator", PointerValue(taPositionAlloc));
    mobilityAdhoc.SetPositionAllocator(taPositionAlloc);
    mobilityAdhoc.Install(adhocNodes);
    streamIndex += mobilityAdhoc.AssignStreams(adhocNodes, streamIndex);

    AodvHelper aodv;
    OlsrHelper olsr;
    DsdvHelper dsdv;
    DsrHelper dsr;
    DsrMainHelper dsrMain;
    Ipv4ListRoutingHelper list;
    InternetStackHelper internet;

    if (m_protocolName == "OLSR")
    {
        list.Add(olsr, 100);
        internet.SetRoutingHelper(list);
        internet.Install(adhocNodes);
    }
    else if (m_protocolName == "AODV")
    {
        list.Add(aodv, 100);
        internet.SetRoutingHelper(list);
        internet.Install(adhocNodes);
    }
    else if (m_protocolName == "DSDV")
    {
        list.Add(dsdv, 100);
        internet.SetRoutingHelper(list);
        internet.Install(adhocNodes);
    }
    else if (m_protocolName == "DSR")
    {
        internet.Install(adhocNodes);
        dsrMain.Install(dsr, adhocNodes);

        // Trace DSR control packets
        Config::ConnectWithoutContext("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Mac/MacTx",
                                      MakeCallback(&TraceDsrControlPackets));
    }
    else
    {
        NS_FATAL_ERROR("No such protocol:" << m_protocolName);
    }

    NS_LOG_INFO("Assigning IP address");
    Ipv4AddressHelper addressAdhoc;
    addressAdhoc.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer adhocInterfaces;
    adhocInterfaces = addressAdhoc.Assign(adhocDevices);

    OnOffHelper onoff1("ns3::UdpSocketFactory", Address());
    onoff1.SetAttribute("OnTime", StringValue("ns3::ConstantRandomVariable[Constant=1.0]"));
    onoff1.SetAttribute("OffTime", StringValue("ns3::ConstantRandomVariable[Constant=0.0]"));

    for (int i = 0; i < m_nSinks; i++)
    {
        Ptr<Socket> sink = SetupPacketReceive(adhocInterfaces.GetAddress(i), adhocNodes.Get(i));
        AddressValue remoteAddress(InetSocketAddress(adhocInterfaces.GetAddress(i), port));
        onoff1.SetAttribute("Remote", remoteAddress);

        Ptr<UniformRandomVariable> var = CreateObject<UniformRandomVariable>();
        ApplicationContainer temp = onoff1.Install(adhocNodes.Get(i + m_nSinks));
        temp.Start(Seconds(var->GetValue(100.0, 101.0)));
        temp.Stop(Seconds(TotalTime));

        // Track packets sent for DSR
        if (m_protocolName == "DSR")
        {
            temp.Get(0)->TraceConnectWithoutContext("Tx",
                                                    MakeCallback(&RoutingExperiment::PacketSent, this));
        }
    }

    if (m_flowMonitor)
    {
        flowmon = flowmonHelper.InstallAll();
    }

    NS_LOG_INFO("Run Simulation.");
    LogMetrics(); // Start logging metrics every second

    Simulator::Stop(Seconds(TotalTime));
    Simulator::Run();

    if (m_flowMonitor)
    {
        flowmon->SerializeToXmlFile(tr_name + ".flowmon", false, false);
    }

    Simulator::Destroy();
}
