#!/bin/bash

set -e
source ./build/names.source

rm -rf "${iso_dir}" "${iso}"
mkdir -p "${iso_dir}/boot/grub"

cat > "${iso_dir}/boot/grub/grub.cfg" <<EOF
set timeout=0

menuentry "${kernel} at ${makeiso_kernel}" {
    multiboot2 ${makeiso_kernel}
    clear
    boot
    echo 'Failed to boot ${makeiso_kernel}.'
}
EOF

cp ${kernel_location} "${iso_dir}${makeiso_kernel}"
grub-mkrescue -o "${iso}" "${iso_dir}" \
  --compress=xz \
  --fonts= \
  --locales= \
  --themes= \
  --install-modules="normal iso9660 echo multiboot2" \
  --modules="normal iso9660 echo multiboot2"

echo "ISO created: $ISO_NAME"
