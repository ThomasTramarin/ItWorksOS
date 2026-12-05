# Storage Subsystem

The storage subsystem provides a hardware-independent interface for accessing block storage devices. It allows kernel components to perform read and write operations without depending on the underlying storage technology or hardware-specific driver implementation.

The subsystem also provides partition management, allowing storage devices to be divided into smaller logical devices that can be accessed independently.

## Architecture

The subsystem is divided into two main components:

- **Storage Devices**: provide a common interface for accessing block-oriented storage devices through sector-based read and write operations.
- **Partition Management**: discovers, creates and manages logical storage devices by parsing partition tables. Currently, only the Master Boot Record (MBR) format is supported.

## Storage Devices

A storage device represents a block-oriented storage medium and exposes a common interface for reading and writing sectors.

Each storage device contains:

- **Name**: a unique identifier used to retrieve the device within the subsystem (e.g. `ata0`, `ata1`, `ata0p1`).
- **Capacity**: the total number of addressable sectors.
- **Sector size**: the size, in bytes, of each logical sector.
- **Kind**: identifies the type of storage device, distinguishing between physical disks and partitions.
- **Operations**: a set of function pointers implementing the device-specific operations.

The `kind` property determines how a storage device is managed and removed by the subsystem.

Storage devices are registered in a global intrusive linked list named `storage_devices`.

## Disks

A disk is a storage device representing an entire block storage medium.

Its capacity represents the total number of addressable sectors, starting from LBA 0. Its read and write operations are provided by the hardware driver responsible for the device.

The driver is responsible for:

- Allocating and initializing the disk device.
- Providing its properties and I/O operations.
- Registering the device with the storage subsystem.
- Triggering partition discovery after successful registration.
- Releasing the disk's memory when the device is removed.

> The storage subsystem does not take ownership of disk devices. Their memory remains owned by the driver that created them.

## Partition Devices

A partition is represented as a storage device backed by another storage device.

Unlike a disk, a partition does not directly interact with hardware. Instead, its I/O operations delegate requests to its parent device while applying the partition's starting sector as an offset.

A partition contains:

- **Parent device**: the storage device containing the partition.
- **Starting sector**: the first sector of the partition within the parent device.
- **Capacity**: the total number of sectors belonging to the partition.

For example, consider a disk with the following layout:

| Device | Starting LBA | Sector count |
|---|---:|---:|
| `ata0` | 0 | 133120 |
| `ata0p1` | 2048 | 65536 |
| `ata0p2` | 67584 | 65536 |

A request to read sector 10 from `ata0p1` is translated into a request to read sector 2058 from its parent device.

The partition therefore exposes the same interface as a regular storage device, allowing higher-level components to access it without knowing whether it represents an entire disk or only a portion of one. This is possible because a partition is just a struct with a storage device struct as the first element.

### Partition Ownership

Partition devices are owned and managed by the storage subsystem rather than by the hardware driver.

When a partition is created, the subsystem allocates and initializes its storage device representation, configures its parent relationship and I/O operations, and registers it in the global device list.

The hardware driver does not need to manage individual partitions or allocate their memory.

This separation ensures that partition management remains independent of the underlying storage driver.

## Partition Management

The partition management component is responsible for discovering and creating partition devices from supported partition table formats.

Currently, the subsystem focuses on the Master Boot Record (MBR) format.

### Partition Discovery

After registering a disk, the driver can request partition discovery by calling:

`storage_probe_partitions()`

The function reads the first sector of the disk and passes its contents to the MBR parser.

The function creates and registers a storage device for each valid partition.

The MBR parser is responsible for interpreting the partition table entries, while the storage subsystem handles the creation and registration of the corresponding partition devices.

Invalid or unsupported partition are not registered.

### Partition Removal

When a disk is removed, all partitions backed by that disk must also be removed.

The `storage_remove()` function handles this process automatically.

For a disk device, it:

1. Finds all registered partition devices whose parent is the specified disk.
2. Destroys each partition.
3. Unregisters the disk.

For a partition device, `storage_remove()` removes only that partition.

> `storage_remove()` does not free the memory belonging to the disk itself. Since disk ownership remains with the hardware driver, the driver must release its own resources after the storage subsystem has completed the removal process.
