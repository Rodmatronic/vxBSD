#!/bin/bash

set -e
source ./build/names.source

rm -rf "${iso_dir}" "${iso}"
mkdir -p "${iso_dir}/boot/grub"

cat > "${iso_dir}/boot/grub/grub.cfg" <<EOF
set timeout=30

menuentry "${kernel} at ${makeiso_kernel}" {
    echo -n "Loading ${kernel}... "
    multiboot2 ${makeiso_kernel} root=hd0
    echo Done
    echo -n "Loading ${initrd}... "
    module2 ${makeiso_initrd}
    echo Done
    boot
    echo "Failed to boot ${makeiso_kernel}."
}
menuentry "${kernel} at ${makeiso_kernel} (Diagnostic)" {
    echo -n "Loading ${kernel}... "
    multiboot2 ${makeiso_kernel} root=hd0 diagnostic=1 printf_bg=0xaa5500
    echo Done
    boot
    echo "Failed to boot ${makeiso_kernel}."
}
EOF

cp ${kernel_location} "${iso_dir}${makeiso_kernel}"
cp ${initrd_location} "${iso_dir}"
grub-mkrescue --directory=/usr/lib/grub/i386-pc/ -o  "${iso}" "${iso_dir}"

echo "ISO created: $ISO_NAME"
