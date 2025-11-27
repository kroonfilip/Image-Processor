FROM golang:1.23-alpine AS builder

RUN apk add --no-cache gcc musl-dev

WORKDIR /app

COPY . .

RUN go build -o image-processor

FROM alpine:latest

RUN apk add --no-cache libc6-compat

COPY --from=builder /app/image-processor /usr/local/bin/  

ENTRYPOINT ["image-processor"]

