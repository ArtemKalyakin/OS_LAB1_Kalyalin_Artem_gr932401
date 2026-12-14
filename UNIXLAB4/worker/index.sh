#!/bin/sh

echo "Content-type: text/plain; charset=utf-8"
echo ""

COUNT=$(redis-cli -h redis incr counter)
HOST=$(hostname)

echo "Контейнер: $HOST | Запросов: $COUNT"
