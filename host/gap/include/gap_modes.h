#ifndef _GAP_MODES_H
#define _GAP_MODES_H

typedef enum gap_broadcast_modes_e {
    GAP_BROADCAST_MODE,
} gap_broadcast_modes_t;

typedef enum gap_discovery_modes_e {
    GAP_NON_DISCOVERABLE_MODE,
    GAP_LIMITED_DISCOVERABLE_MODE,
    GAP_GENERAL_DISCOVERABLE_MODE,
} gap_discovery_modes_t;

typedef enum gap_connection_modes_e {
    GAP_NON_CONNECTABLE_MODE,
    GAP_DIRECTED_CONNECTABLE_MODE,
    GAP_UNDIRECTED_CONNECTABLE_MODE,
} gap_connection_modes_t;

typedef enum gap_bonding_modes_e {
    GAP_NON_BONDABLE_MODE,
    GAP_BONDABLE_MODE,
} gap_bonding_modes_t;

typedef enum gap_periodic_advertising_modes_e {
    GAP_PERIODIC_ADVERTISING_SYNCHRONIZABILITY_MODE,
    GAP_PERIODIC_ADVERTISING_MODE,
} gap_periodic_advertising_modes_t;

typedef enum gap_isochronous_broadcast_modes_e {
    GAP_BROADCAST_ISOCHRONOUS_SYNCHRONIZABILITY_MODE,
    GAP_BROADCAST_ISOCHRONOUS_BROADCASTING_MODE,
} gap_isochronous_broadcast_modes_t;

typedef struct gap_peripheral_modes_s {
    gap_discovery_modes_t discovery_mode;
    gap_connection_modes_t connection_mode;
    gap_bonding_modes_t bonding_mode;
} gap_peripheral_modes_t;

#endif  // _GAP_MODES_H