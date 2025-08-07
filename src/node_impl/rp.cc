#include "rp.h"

#include <cassert>
#include <cstring>

// Appended at the start of a segment or a broadcast message
struct RPPacketHeader {
private:
    RPPacketHeader() = default;

public:                                            
    bool is_broadcast = false;                         
    IPAddress sender_ip = 0;             //                 + IPAddress of the node sending the packet

                                         //  ────╮          + Fields in the header for broadcast packets:
    MACAddress broadcast_src_ip = 0;     //      |              - IPAddress of the node whose data is being advertised
    MACAddress broadcast_src_mac = 0;    //      |───────>      - MACAddress of the node whose data is being adveritsed
    MACAddress broadcast_next_hop = 0;   //      |              - NEXT_HOP node which the advertising node will use to reach the advertised node
    uint32_t broadcast_dist = 0;         //      |              - Distance of advertising node from advertised node
                                         //  ────╯          + Used for advertising the routingTable entries to neighbours   

                                         //  ────╮          + Fields in the header for sending segments:
    MACAddress final_dest_ip = 0;        //      |              - IPAddress of the node to which the segment is to be delivered
    MACAddress final_dest_mac = 0;       //      |───────>      - MACAddress of the node to which the segment is to be delivered
    uint32_t TTL;                        //      |              - Remaining number of nodes which the packet can travel until reaching destination
                                         //  ────╯          + Used for sending segments in the network           

    // Constructor for broadcast packets
    RPPacketHeader(IPAddress sender_ip, MACAddress broadcast_src_mac, MACAddress broadcast_next_hop, IPAddress broadcast_src_ip, uint32_t broadcast_dist) 
    {
        is_broadcast = true;
        this->sender_ip = sender_ip;
        this->broadcast_dist = broadcast_dist;
        this->broadcast_src_mac = broadcast_src_mac;
        this->broadcast_src_ip = broadcast_src_ip;
        this->broadcast_next_hop = broadcast_next_hop;

        TTL = 20;
    }

    // Constructor for message packets
    RPPacketHeader(IPAddress sender_ip, IPAddress final_dest_ip, MACAddress final_dest_mac)
    {
        is_broadcast = false;
        this->sender_ip = sender_ip;
        this->final_dest_ip = final_dest_ip;
        this-> final_dest_mac = final_dest_mac;

        TTL = 20;
    }

    // Function to extract the RPPacketHeader from bytes
    static RPPacketHeader from_bytes(uint8_t const* bytes)
    {
        RPPacketHeader ph;
        memcpy(&ph, bytes, sizeof(ph));
        return ph;
    }
};

// Called by the stimulator for sending segment to dest_ip
void RPNode::send_segment(IPAddress dest_ip, std::vector<uint8_t> const& segment) const
{
    
    if(routingTable.find(dest_ip) != routingTable.end()) {
        // If the entry corresponding to dest_ip is present in the routingTable

        if(routingTable[dest_ip].distance < UINT32_MAX) {
            // If the expected distance to that node is not infinity
            // Get the NEXT_HOP_MAC and the MACAddress of corresponding to dest_ip
            MACAddress final_dest_mac = routingTable[dest_ip].node_mac;
            MACAddress next_hop_mac = routingTable[dest_ip].next_hop_mac;

            auto p_header = RPPacketHeader(ip, dest_ip, final_dest_mac);      //  ────╮          
                                                                              //      |          
            std::vector<uint8_t> packet(sizeof(p_header) + segment.size());   //      |──> Constructing the packet: 
                                                                              //      |     - Initialize the header     
            memcpy(&packet[0], &p_header, sizeof(p_header));                  //      |     - Assign memory for packet     
            memcpy(&packet[sizeof(p_header)], &segment[0], segment.size());   //      |     - Copy header first     
                                                                              //      |     - Copy the segment 
            send_packet(next_hop_mac, packet, true);                          //  ────╯     - Send packet to next_hop_mac          

        }

    } else {
        // If the entry corresponding to dest_ip is not present in the routingTable
        // Broadcast the message to all neighbours in hope that they know the path
          
                                                                          //  ────╮          
        auto p_header = RPPacketHeader(ip, dest_ip, 0);                   //      |          
                                                                          //      |          
        std::vector<uint8_t> packet(sizeof(p_header) + segment.size());   //      |──>  Constructing the packet:
                                                                          //      |         - Initialize the header
        memcpy(&packet[0], &p_header, sizeof(p_header));                  //      |         - Set final_dest_mac to 0  
        memcpy(&packet[sizeof(p_header)], &segment[0], segment.size());   //      |         - Broadcast to neighbours 
                                                                          //      |          
        broadcast_packet_to_all_neighbors(packet, true);                  //  ────╯               

    }
}

// Called by the stimulator whenever a packet arrives for the node
void RPNode::receive_packet(MACAddress src_mac, std::vector<uint8_t> packet, size_t distance)
{  
    // Get the header from the packet
    RPPacketHeader p_header = RPPacketHeader::from_bytes(&packet[0]); 
    
    p_header.TTL -= 1;
    if(p_header.TTL == 0) {
        return;     // Discard the packet if TTL = 0
    }

    if(p_header.is_broadcast && p_header.broadcast_src_mac != mac && p_header.broadcast_next_hop != mac) {
        // If the packet is a broadcast packet, the packet may be used to update the routingTable provided:
        //      + the packet was not advertised by itself
        //      + the path beign advertised doesn't have the next_hop as itself [Split-Horizon]

        if(routingTable.find(p_header.broadcast_src_ip) == routingTable.end()) {
            // If the path to broadcasted IPAddress is not present in the routingTable -> Add the entry to table

            RoutingTableEntry new_entry(p_header.broadcast_dist + distance, p_header.broadcast_src_mac, src_mac, p_header.broadcast_src_ip);
            routingTable[p_header.broadcast_src_ip] = new_entry; 

        } else {
            // If the entry corresponding to IPAddress is already present, update the table entry if:
            //      + the expected distance is same as that one in table -> Indicates that the path is still up -> Reset the entry expire time in table
            //      + the expected distance is less that the one in table -> Change the entry to shorter path

            RoutingTableEntry currEntry = routingTable[p_header.broadcast_src_ip]; 
            if(currEntry.distance >= distance + p_header.broadcast_dist) {
                RoutingTableEntry new_entry(p_header.broadcast_dist + distance, p_header.broadcast_src_mac, src_mac, p_header.broadcast_src_ip);
                routingTable[p_header.broadcast_src_ip] = new_entry; 
                
            }

        }

    } else if(!p_header.is_broadcast && p_header.final_dest_mac == mac) { 
        // If the packet is not a broadcast and was intended for this node
        //    -> tell the stimulator that, "This packet was sent to me."       
        std::vector<uint8_t> segment(packet.begin() + sizeof(p_header), packet.end());
        receive_segment(p_header.sender_ip, segment);

    } else if(!p_header.is_broadcast) {
        // If the packet is not a broadcast and was not intended for this node
        //    -> send the packet down the network
        std::vector<uint8_t> segment(packet.begin() + sizeof(p_header), packet.end());
        send_segment(p_header.final_dest_ip, segment);

    }

}

// Called periodically by the stimulator to ensure effective transmission
void RPNode::do_periodic()
{
    log("Broadcasting");     
                                                       //  ────╮          
    RPPacketHeader p_header(ip, mac, mac, ip, 0);      //      |          
                                                       //      |          
    std::vector<uint8_t> packet(sizeof(p_header));     //      |──>  Sending it's own entry to the neighbours:  
    memcpy(&packet[0], &p_header, sizeof(p_header));   //      |        - advertised node_mac: self's mac   
                                                       //      |        - advertised next_hop: self's mac  
    broadcast_packet_to_all_neighbors(packet, false);  //      |        - advertised node_ip:  self's ip  
                                                       //  ────╯        - expected distance:   0  

    // Sending the enteries corresponding to other nodes present in the routingTable to neigbours
    for(auto it = routingTable.begin(); it != routingTable.end(); it++) {
        (*it).second.table_TTL -= 1;

        if((*it).second.table_TTL > 0) {
            // If the entry in routingTable is not expired -> advertise
            RoutingTableEntry currEntry = (*it).second;
            RPPacketHeader t_header(ip, currEntry.node_mac, currEntry.next_hop_mac, currEntry.node_ip, currEntry.distance);

            std::vector<uint8_t> t_packet(sizeof(t_header));
            memcpy(&t_packet[0], &t_header, sizeof(t_header));
            
            broadcast_packet_to_all_neighbors(t_packet, false);  

        } else {
            // If the entry is expired -> Set expected distance to infinity
            (*it).second.distance = UINT32_MAX;

        }
    }

}