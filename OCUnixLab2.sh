#!/bin/sh

SHARED_DIR="/shared"
LOCK_FILE="$SHARED_DIR/.lock"

CONTAINER_ID=$(od -An -N4 -tx1 /dev/urandom | tr -d ' \n')
echo "Мой ID: $CONTAINER_ID"

FILE_COUNTER=0

while true; do
    FILE_COUNTER=$((FILE_COUNTER + 1))

    (
        flock -x 9
        
        NUM=1
        while true; do
            FNAME=$(printf "%03d" "$NUM")
            FILE_PATH="$SHARED_DIR/$FNAME"
            
            if [ ! -f "$FILE_PATH" ]; then
                touch "$FILE_PATH"
                break
            fi
            NUM=$((NUM + 1))
        done
    ) 9> "$LOCK_FILE"

    echo "$CONTAINER_ID $FILE_COUNTER" > "$FILE_PATH"

    sleep 1

    rm -f "$FILE_PATH"

    sleep 1
done
