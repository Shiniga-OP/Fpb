# uso: make fpbc CODIGO=teste SAIDA=prog [TRAZER=1] [OTIMI="-O1"]
# ">" no lugar do tab no começo dos comandos
.RECIPEPREFIX = >
SHELL = /data/data/com.termux/files/usr/bin/bash
DESTINO = /data/data/com.termux/files/usr/bin/fpb
COPIA = $(HOME)/fpb

.PHONY: copiar fpbc fpb-as fpb-ld

# refaz a cópia de trabalho a partir do repositório
copiar:
> cp $(wildcard $(HOME)/fpbc.sh $(HOME)/fpb-as.sh $(HOME)/fpb-ld.sh) "$(CASA)/pacotes/fpb"
> rm -rf "$(COPIA)"
> tar -C "$(CASA)/pacotes" --exclude='fpb/.git' -cf - fpb | tar -C "$(HOME)" -xf -
> mkdir -p "$(DESTINO)"

fpbc: copiar
ifneq ($(TRAZER),1)
> cd "$(COPIA)" && fpbc compilador/fpbc.fpb -s fpbc $(OTIMI)
endif
> cd "$(COPIA)" && if [ -f fpbc ]; then mv -f fpbc "$(DESTINO)/"; fi
> cp -rf "$(COPIA)/fpb-kit/biblis" "$(DESTINO)/"
> cp "$(COPIA)/testes/$(CODIGO).fpb" "$(COPIA)/"
> @echo tempo de compilação
> cd "$(COPIA)" && export FPB_RAIZ="$(DESTINO)/biblis" && time "$(DESTINO)/fpbc" $(CODIGO).fpb -s $(SAIDA) -asm

fpb-as: copiar
ifneq ($(TRAZER),1)
> cd "$(COPIA)" && fpbc montador/fpb-as.fpb -s fpb-as $(OTIMI)
endif
> cd "$(COPIA)" && if [ -f fpb-as ]; then mv -f fpb-as "$(DESTINO)/"; fi
> cp -rf "$(COPIA)/fpb-kit/biblis" "$(DESTINO)/"
> cp "$(COPIA)/testes/$(CODIGO).fpb" "$(COPIA)/"
> cd "$(COPIA)" && export FPB_RAIZ="$(DESTINO)/biblis" && fpbc $(CODIGO).fpb -s $(CODIGO) -asm
> @echo tempo de montagem
> cd "$(COPIA)" && time "$(DESTINO)/fpb-as" $(CODIGO).asm -s $(SAIDA).o

# precisa do fpbc e do fpb-as já instalados
fpb-ld: copiar
ifneq ($(TRAZER),1)
> cd "$(COPIA)" && fpbc ligador/fpb-ld.fpb -s fpb-ld $(OTIMI)
endif
> cd "$(COPIA)" && if [ -f fpb-ld ]; then mv -f fpb-ld "$(DESTINO)/"; fi
> cp -rf "$(COPIA)/fpb-kit/biblis" "$(DESTINO)/"
> cp "$(COPIA)/testes/$(CODIGO).fpb" "$(COPIA)/"
> @echo tempo de compilação com o montador e o ligador
> cd "$(COPIA)" && export FPB_RAIZ="$(DESTINO)/biblis" && time "$(DESTINO)/fpbc" $(CODIGO).fpb -s $(SAIDA) -montador "$(DESTINO)/fpb-as" -ligador "$(DESTINO)/fpb-ld"
> cd "$(COPIA)" && ./$(SAIDA)
