FROM alpine:latest

COPY OCUnixLab2.sh /usr/local/bin/OCUnixLab2.sh

RUN chmod +x /usr/local/bin/OCUnixLab2.sh

ENTRYPOINT ["/usr/local/bin/OCUnixLab2.sh"]
