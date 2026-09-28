#!/bin/bash

set -e
source ./build/names.source

rm -rf "${iso_dir}" "${iso}"
mkdir -p "${iso_dir}/boot/grub"

cat > "${iso_dir}/boot/grub/grub.cfg" <<EOF
set timeout=30

menuentry "${kernel} at ${makeiso_kernel}" {
    multiboot2 ${makeiso_kernel} root=rd0 diagnostic=1 console=tty1
    echo -n "${makeiso_kernel},"
    module2 ${makeiso_initrd}
    echo -n "${makeiso_initrd}"
    boot
}
EOF

cp ${kernel_location} "${iso_dir}${makeiso_kernel}"
cp ${initrd_location} "${iso_dir}"
grub-mkrescue --directory=/usr/lib/grub/i386-pc/ -o  "${iso}" "${iso_dir}"

echo "ISO created: $ISO_NAME"
