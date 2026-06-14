#!/bin/bash

set -e
source ./build/names.source

rm -rf "${iso_dir}" "${iso}"
mkdir -p "${iso_dir}/boot/"

cp 	/usr/share/limine/limine-bios-cd.bin \
	/usr/share/limine/limine-uefi-cd.bin \
	/usr/share/limine/limine-bios.sys \
	${iso_dir}/boot
cp ${kernel_location} "${iso_dir}${makeiso_kernel}"


cat > "${iso_dir}/boot/limine.conf" <<EOF
timeout: 5
/vxBSD
	protocol: multiboot2
	kernel_path: boot():/xbsd

EOF

xorriso -as mkisofs -R -r -J -b boot/limine-bios-cd.bin \
        -no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus \
        -apm-block-size 2048 --efi-boot boot/limine-uefi-cd.bin \
        -efi-boot-part --efi-boot-image --protective-msdos-label \
        ${iso_dir} -o ${iso}

limine bios-install ${iso}

echo "ISO created: $ISO_NAME"
