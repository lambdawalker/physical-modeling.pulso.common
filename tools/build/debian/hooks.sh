#!/bin/sh
# Install the shared hooks into a Debian package staging tree.
set -eu
root=$1
product=$2
package=$3
version=$4
for hook in preinst postinst postrm; do
    sed -e "s/@package@/$package/g" -e "s/@product@/$product/g" -e "s/@version@/$version/g" \
        "$(dirname "$0")/$hook" > "$root/DEBIAN/$hook"
    chmod 755 "$root/DEBIAN/$hook"
done
