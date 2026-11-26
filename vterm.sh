if [ "$#" -gt 1 ]; then
    echo "usage: $0 [aqxe_file]" >&2
    exit 1
fi

AQXE_FILE="${1:-asm/aqxe/tetris.aqxe}"

if [ ! -f "$AQXE_FILE" ]; then
    echo "aqxe file not found: $AQXE_FILE" >&2
    exit 1
fi

trap "trap - SIGTERM && kill -- -$$" SIGINT SIGTERM EXIT
socat -d -d pty,raw,echo=0,crtscts=1,link=./eagleterm pty,crtscts=1,raw,echo=0,link=./eagleterm_rx > /dev/null  2>/dev/null &

echo STARTING EAGLEEMU
builddir/eagleemu  eagleterm -a "$AQXE_FILE" &



until [ -e ./eagleterm_rx ]
do
     sleep 0.5
done


picocom ./eagleterm_rx -f h --omap crlf --imap lfcrlf -d 8 -p 1
killall eagleemu -9
