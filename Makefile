PY := python3

.PHONY: explore ecdh ecdsa crack nonce subgroups web test clean

explore:        ## plot the curve and walk the cyclic group
	$(PY) explore.py

ecdh:           ## Diffie-Hellman key exchange demo
	$(PY) ecdh.py

ecdsa:          ## sign/verify demo
	$(PY) ecdsa.py

crack:          ## break the toy curve (brute force + BSGS)
	$(PY) crack.py

nonce:          ## nonce-reuse attack: recover the key from two signatures
	$(PY) nonce_reuse.py

subgroups:      ## point-order census: the structure theorem on three curves
	$(PY) subgroups.py

web:            ## interactive curve visualization in the browser
	xdg-open web/index.html

test:           ## run the unit tests
	$(PY) -m unittest -v

clean:
	rm -rf __pycache__
