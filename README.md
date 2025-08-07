# Routing Protocol for RPNode

This protocol implements a simple routing mechanism for network nodes (`RPNode`) using a `RoutingTable` for each node. The protocol facilitates both direct and broadcast packet transmission across nodes in a simulated network, efficiently updating and maintaining paths based on broadcast messages and routing table entries.

## Table of Contents
- [Structure](#structure)
  - [RPPacketHeader](#rppacketheader)
  - [RoutingTableEntry](#routingtableentry)
- [Core Functions](#core-functions)
  - [send_segment](#send_segment)
  - [receive_packet](#receive_packet)
  - [do_periodic](#do_periodic)
- [Protocol Workflow](#protocol-workflow)
  - [Direct Transmission](#direct-transmission)
  - [Broadcast Transmission](#broadcast-transmission)

---

## Structure

### `RPPacketHeader`

The `RPPacketHeader` structure defines the format for routing protocol packets:
- **is_broadcast**: Boolean value to check if a packet is for broadcast.
- **sender_ip**: IP address of the node sending the packet.
- **Broadcast-specific fields**:
  - **broadcast_src_ip**: IP address of the node being advertised.
  - **broadcast_src_mac**: MAC address of the node being advertised.
  - **broadcast_next_hop**: MAC address of the next hop to reach the advertised node.
  - **broadcast_dist**: Distance to the advertised node.
- **Direct Transmission fields**:
  - **final_dest_ip**: IP address of the intended final destination.
  - **final_dest_mac**: MAC address of the intended final destination.
  - **TTL**: Time-to-Live; decrements with each hop and determines packet lifespan.

### `RoutingTableEntry`

The `RoutingTableEntry` structure represents a routing entry for each node:
- **distance**: Expected distance to the target node.
- **node_mac**: MAC address of the destination node.
- **node_ip**: IP address of the destination node.
- **next_hop_mac**: MAC address of the next hop in the path.
- **table_TTL**: Time-to-Live for the routing entry in the table.

---

## Core Functions

### `send_segment`

The `send_segment` function is responsible for:
1. Checking if the destination IP (`dest_ip`) is in the routing table.
2. Constructing a packet using `RPPacketHeader` and segment data if the route is available.
3. Sending the packet to the `next_hop_mac` if the distance is valid.
4. Broadcasting to all neighbors if the `dest_ip` is not found in the routing table.

### `receive_packet`

The `receive_packet` function processes incoming packets:
1. Decrements TTL in the `RPPacketHeader` to check packet validity.
2. If `is_broadcast` is `true`, the packet is processed to update the routing table.
3. If `is_broadcast` is `false`, the packet is checked for direct transmission to this node or for forwarding to the next hop if not intended for this node.

### `do_periodic`

The `do_periodic` function:
1. Periodically broadcasts the node’s own data to neighbors.
2. Updates and advertises entries in the `routingTable` to neighbors.
3. Removes expired entries by setting their distance to infinity.

---

## Protocol Workflow

### Direct Transmission

When `send_segment` is called, it:
1. Verifies the routing table entry for the target node.
2. Constructs the packet and sends it to the next hop.
3. Broadcasts to neighbors if no path is found.

### Broadcast Transmission

Upon receiving a broadcast packet:
1. The `receive_packet` function updates the routing table if the broadcast route improves or confirms an existing path.
2. Periodic broadcasts ensure neighboring nodes are updated with the latest route information.