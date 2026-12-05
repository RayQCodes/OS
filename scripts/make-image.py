"""Pack the PeachOS boot sector, kernel and user files into a FAT16 image."""

import struct
import sys
from pathlib import Path


def write_image(output, boot, kernel, files):
    sector_size, sectors_per_cluster, reserved, copies, root_entries = (
        struct.unpack_from("<HBHBH", boot, 11)
    )
    sectors = struct.unpack_from("<I", boot, 32)[0]
    sectors_per_fat = struct.unpack_from("<H", boot, 22)[0]
    fat_size = sectors_per_fat * sector_size
    cluster_size = sectors_per_cluster * sector_size
    root_size = root_entries * 32
    fat_offset = reserved * sector_size
    root_offset = fat_offset + copies * fat_size
    data_offset = root_offset + root_size

    if len(boot) != sector_size or len(kernel) > 100 * sector_size:
        raise ValueError("Boot sector or kernel exceeds the boot loader's read size")
    if len(files) > root_entries:
        raise ValueError("Too many files for the FAT16 root directory")

    fat = bytearray(fat_size)
    struct.pack_into("<HH", fat, 0, 0xFFF8, 0xFFFF)
    root = bytearray(root_size)
    cluster = 2

    with output.open("wb") as image:
        image.truncate(sectors * sector_size)
        image.write(boot)
        image.write(kernel)
        for index, file in enumerate(files):
            stem, extension = file.name.upper().split(".")
            short_name = f"{stem:8}{extension:3}".encode("ascii")
            if len(short_name) != 11:
                raise ValueError(f"Expected an 8.3 filename, got {file.name}")
            content = file.read_bytes()
            count = (len(content) + cluster_size - 1) // cluster_size
            offset = data_offset + (cluster - 2) * cluster_size
            if offset + count * cluster_size > sectors * sector_size:
                raise ValueError("Files exceed the FAT16 data region")

            struct.pack_into("<11sB14xHI", root, index * 32, short_name,
                             0x20, cluster if count else 0, len(content))
            image.seek(offset)
            image.write(content)
            for chain_index in range(count):
                next_cluster = 0xFFFF if chain_index == count - 1 else cluster + 1
                struct.pack_into("<H", fat, cluster * 2, next_cluster)
                cluster += 1

        image.seek(fat_offset)
        image.write(fat * copies)
        image.write(root)


if __name__ == "__main__":
    output, boot, kernel, *files = map(Path, sys.argv[1:])
    write_image(output, boot.read_bytes(), kernel.read_bytes(), files)
