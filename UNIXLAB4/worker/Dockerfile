FROM alpine:latest

RUN apk update && apk add redis

RUN adduser -D -h /var/www/localhost worker

COPY worker.sh /usr/local/bin/worker.sh
COPY index.sh /var/www/localhost/cgi-bin/index.sh

RUN chmod +x /usr/local/bin/worker.sh
RUN chmod +x /var/www/localhost/cgi-bin/index.sh

RUN mkdir -p /var/www/localhost/htdocs
RUN chown -R worker:worker /var/www/localhost

USER worker

ENTRYPOINT ["/usr/local/bin/worker.sh"]
