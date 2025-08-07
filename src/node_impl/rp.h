#ifndef RP_H
#define RP_H

#include "../node.h"

#include <vector>
#include <map>
#include <set>

// Used for creating an entry in the table
struct RoutingTableEntry 
{
                                   //  ────╮          
    uint32_t distance = 0;         //      |     + Expected distance to node    
                                   //      |          
    MACAddress node_mac = 0;       //      |──>  + MACAddress of the node
    IPAddress node_ip = 0;         //      |     + IPAddress of the node     
                                   //      |          
    MACAddress next_hop_mac = 0;   //      |     + NEXT_HOP node's mac     
    uint32_t table_TTL = 30;       //  ────╯     + Remaining time for which the entry is valid     

    // Constructors for creating an object of RoutingTableEntry
    RoutingTableEntry() = default;
    RoutingTableEntry(uint32_t distance, MACAddress node_mac, MACAddress next_hop_mac, IPAddress node_ip) 
    {
        this->distance = distance;
        this->node_mac = node_mac;
        this->node_ip = node_ip;
        this->next_hop_mac = next_hop_mac;
        this->table_TTL = 30;
    }
     
};

class RPNode : public Node {
    // routingTable is a map which gives the desired path to dest_ip and other information
    mutable std::map <IPAddress, RoutingTableEntry> routingTable; 
    
public:
    /*
     * NOTE You may not modify the constructor of this class
     */
    RPNode(Simulation* simul, MACAddress mac, IPAddress ip) : Node(simul, mac, ip) { }

    void send_segment(IPAddress dest_ip, std::vector<uint8_t> const& segment) const override;
    void receive_packet(MACAddress src_mac, std::vector<uint8_t> packet, size_t distance) override;
    void do_periodic() override;
};

#endif
