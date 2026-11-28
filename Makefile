PY := python3

.PHONY: explore ecdh ecdsa crack test clean

explore:        ## plot the curve and walk the cyclic group
	$(PY) explore.py

ecdh:           ## Diffie-Hellman key exchange demo
	$(PY) ecdh.py

ecdsa:          ## sign/verify demo
	$(PY) ecdsa.py

crack:          ## break the toy curve (brute force + BSGS)
	$(PY) crack.py

test:           ## run the unit tests
	$(PY) -m unittest -v

clean:
	rm -rf __pycache__
