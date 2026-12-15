#!/bin/sh

echo "Content-type: text/plain; charset=utf-8"
echo ""

QS="$QUERY_STRING"
HOST=$(hostname)

case "$QS" in
    action=add*)
        TASK=$(echo "$QS" | sed 's/.*task=//' | sed 's/+/ /g')
        redis-cli -h redis lpush tasks "$TASK" > /dev/null
        echo "Контейнер $HOST добавил задачу: $TASK"
        ;;
    action=list)
        echo "Контейнер $HOST показывает список задач:"
        redis-cli -h redis lrange tasks 0 -1
        ;;
    action=clear)
        redis-cli -h redis del tasks > /dev/null
        echo "Контейнер $HOST очистил список задач"
        ;;
    *)
        echo "Я контейнер $HOST. Сервис работает."
        echo "Добавить: curl 'localhost:8080/?action=add&task=Моя_задача'"
        echo "Показать: curl 'localhost:8080/?action=list'"
        echo "Очистить: curl 'localhost:8080/?action=clear'"
        ;;
esac
